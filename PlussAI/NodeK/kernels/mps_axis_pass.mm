// The Metal passes: one compute kernel per element type, reading the same taps as the CPU.

#include "axis_pass.h"

#if defined(__APPLE__)

#include <pluss/exception.h>

#include "CodeM/native/mps/BufferCacheMM.h"
#include "CodeM/native/mps/MPSRuntimeMM.h"

#import <Metal/Metal.h>

#include <algorithm>
#include <mutex>
#include <string>
#include <type_traits>

namespace pluss::ai::detail::plane::mps {
namespace {

using ::pluss::Series;
namespace runtime = ::pluss::codem::native::mps;

constexpr const char* kSource = R"metal(
#include <metal_stdlib>
using namespace metal;

struct Shape {
  uint in;
  uint out;
  uint inner;
  uint width;
  int precision;
};

// gid is (inner position, output position, outer position).
kernel void weigh_f32(const device float* x [[buffer(0)]], device float* y [[buffer(1)]],
                      const device int* count [[buffer(2)]], const device int* index [[buffer(3)]],
                      const device float* weight [[buffer(4)]], constant Shape& s [[buffer(5)]],
                      uint3 gid [[thread_position_in_grid]]) {
  const uint i = gid.y;
  float sum = 0.0f;
  for (int j = 0; j < count[i]; ++j) {
    const uint tap = i * s.width + uint(j);
    sum += x[(ulong(gid.z) * s.in + uint(index[tap])) * s.inner + gid.x] * weight[tap];
  }
  y[(ulong(gid.z) * s.out + i) * s.inner + gid.x] = sum;
}

kernel void weigh_u8(const device uchar* x [[buffer(0)]], device uchar* y [[buffer(1)]],
                     const device int* count [[buffer(2)]], const device int* index [[buffer(3)]],
                     const device short* weight [[buffer(4)]], constant Shape& s [[buffer(5)]],
                     uint3 gid [[thread_position_in_grid]]) {
  const uint i = gid.y;
  int sum = s.precision > 0 ? 1 << (s.precision - 1) : 0;
  for (int j = 0; j < count[i]; ++j) {
    const uint tap = i * s.width + uint(j);
    sum += int(x[(ulong(gid.z) * s.in + uint(index[tap])) * s.inner + gid.x]) * int(weight[tap]);
  }
  y[(ulong(gid.z) * s.out + i) * s.inner + gid.x] = uchar(clamp(sum >> s.precision, 0, 255));
}

kernel void max_f32(const device float* x [[buffer(0)]], device float* y [[buffer(1)]],
                    const device int* count [[buffer(2)]], const device int* index [[buffer(3)]],
                    device int* arg [[buffer(4)]], constant Shape& s [[buffer(5)]],
                    uint3 gid [[thread_position_in_grid]]) {
  const uint i = gid.y;
  const ulong to = (ulong(gid.z) * s.out + i) * s.inner + gid.x;
  float best = -INFINITY;
  int at = -1;
  for (int j = 0; j < count[i]; ++j) {
    const int from = index[i * s.width + uint(j)];
    const float value = x[(ulong(gid.z) * s.in + uint(from)) * s.inner + gid.x];
    if (j == 0 || value > best || isnan(value)) {
      best = value;
      at = from;
    }
  }
  y[to] = best;
  arg[to] = at;
}

kernel void collect_f32(const device float* x [[buffer(0)]], device float* y [[buffer(1)]],
                        const device int* count [[buffer(2)]], const device int* index [[buffer(3)]],
                        const device int* arg [[buffer(4)]], constant Shape& s [[buffer(5)]],
                        uint3 gid [[thread_position_in_grid]]) {
  const uint j = gid.y;
  float sum = 0.0f;
  for (int n = 0; n < count[j]; ++n) {
    const ulong from = (ulong(gid.z) * s.in + uint(index[j * s.width + uint(n)])) * s.inner + gid.x;
    if (arg[from] == int(j)) sum += x[from];
  }
  y[(ulong(gid.z) * s.out + j) * s.inner + gid.x] = sum;
}

template <typename T>
void copy_one(const device T* x, device T* y, const device int* count, const device int* index, constant T& fill,
              constant Shape& s, uint3 gid) {
  const uint i = gid.y;
  const ulong to = (ulong(gid.z) * s.out + i) * s.inner + gid.x;
  y[to] = count[i] ? x[(ulong(gid.z) * s.in + uint(index[i * s.width])) * s.inner + gid.x] : fill;
}

#define COPY_KERNEL(NAME, T)                                                                                      \
  kernel void NAME(const device T* x [[buffer(0)]], device T* y [[buffer(1)]], const device int* count [[buffer(2)]], \
                   const device int* index [[buffer(3)]], constant T& fill [[buffer(4)]],                         \
                   constant Shape& s [[buffer(5)]], uint3 gid [[thread_position_in_grid]]) {                      \
    copy_one<T>(x, y, count, index, fill, s, gid);                                                                \
  }
COPY_KERNEL(copy_1, uchar)
COPY_KERNEL(copy_2, ushort)
COPY_KERNEL(copy_4, uint)
COPY_KERNEL(copy_8, uint2)

// Both axes at once. A plane is [height, width]; `down` and `across` are the taps along each, and gid is (output column,
// output row, plane).
struct Window {
  uint in_h;
  uint in_w;
  uint out_h;
  uint out_w;
  uint width_h;
  uint width_w;
};

#define WINDOW_TAPS                                                                                \
  const device int* count_h [[buffer(2)]], const device int* index_h [[buffer(3)]],                 \
  const device int* count_w [[buffer(5)]], const device int* index_w [[buffer(6)]],                 \
  constant Window& s [[buffer(8)]]

kernel void window_f32(const device float* x [[buffer(0)]], device float* y [[buffer(1)]], WINDOW_TAPS,
                       const device float* weight_h [[buffer(4)]], const device float* weight_w [[buffer(7)]],
                       uint3 gid [[thread_position_in_grid]]) {
  const ulong plane = ulong(gid.z) * s.in_h * s.in_w;
  float sum = 0.0f;
  for (int i = 0; i < count_h[gid.y]; ++i) {
    const uint down = gid.y * s.width_h + uint(i);
    const ulong row = plane + ulong(index_h[down]) * s.in_w;
    float along = 0.0f;
    for (int j = 0; j < count_w[gid.x]; ++j) {
      const uint tap = gid.x * s.width_w + uint(j);
      along += x[row + uint(index_w[tap])] * weight_w[tap];
    }
    sum += along * weight_h[down];
  }
  y[(ulong(gid.z) * s.out_h + gid.y) * s.out_w + gid.x] = sum;
}

// For windows too large for one thread: a threadgroup per output, each thread taking every n-th value of the window.
kernel void window_grouped_f32(const device float* x [[buffer(0)]], device float* y [[buffer(1)]], WINDOW_TAPS,
                               const device float* weight_h [[buffer(4)]], const device float* weight_w [[buffer(7)]],
                               threadgroup float* part [[threadgroup(0)]], uint3 gid [[threadgroup_position_in_grid]],
                               uint3 place [[thread_position_in_threadgroup]], uint3 group [[threads_per_threadgroup]]) {
  const uint me = place.x;
  const uint threads = group.x;
  const ulong plane = ulong(gid.z) * s.in_h * s.in_w;
  const uint tall = uint(count_h[gid.y]);
  const uint wide = uint(count_w[gid.x]);
  float sum = 0.0f;
  const uint rows_on = threads / wide;
  const uint columns_on = threads % wide;
  for (uint i = me / wide, j = me % wide; i < tall;) {
    const uint down = gid.y * s.width_h + i;
    const uint tap = gid.x * s.width_w + j;
    sum += x[plane + ulong(index_h[down]) * s.in_w + uint(index_w[tap])] * weight_w[tap] * weight_h[down];
    i += rows_on;
    j += columns_on;
    if (j >= wide) {
      j -= wide;
      ++i;
    }
  }
  part[me] = sum;
  threadgroup_barrier(mem_flags::mem_threadgroup);
  if (me == 0) {
    float total = 0.0f;
    for (uint t = 0; t < threads; ++t) total += part[t];
    y[(ulong(gid.z) * s.out_h + gid.y) * s.out_w + gid.x] = total;
  }
}

// Of two (value, position) candidates, as a row-major scan would keep them: a NaN beats a number, the later of two NaNs
// stays, and of equal numbers the earlier one.
inline bool beats(float value, int at, float best, int best_at) {
  if (isnan(value)) return !isnan(best) || at > best_at;
  if (isnan(best)) return false;
  return value > best || (value == best && at < best_at);
}

kernel void window_max_f32(const device float* x [[buffer(0)]], device float* y [[buffer(1)]], WINDOW_TAPS,
                           device int* arg [[buffer(4)]], uint3 gid [[thread_position_in_grid]]) {
  const ulong plane = ulong(gid.z) * s.in_h * s.in_w;
  float best = -INFINITY;
  int at = -1;
  for (int i = 0; i < count_h[gid.y]; ++i) {
    const int row = index_h[gid.y * s.width_h + uint(i)];
    for (int j = 0; j < count_w[gid.x]; ++j) {
      const int position = row * int(s.in_w) + index_w[gid.x * s.width_w + uint(j)];
      const float value = x[plane + uint(position)];
      if (at < 0 || value > best || isnan(value)) {
        best = value;
        at = position;
      }
    }
  }
  const ulong to = (ulong(gid.z) * s.out_h + gid.y) * s.out_w + gid.x;
  y[to] = best;
  arg[to] = at;
}

kernel void window_max_grouped_f32(const device float* x [[buffer(0)]], device float* y [[buffer(1)]], WINDOW_TAPS,
                                   device int* arg [[buffer(4)]], threadgroup float* part [[threadgroup(0)]],
                                   threadgroup int* part_at [[threadgroup(1)]],
                                   uint3 gid [[threadgroup_position_in_grid]],
                                   uint3 place [[thread_position_in_threadgroup]],
                                   uint3 group [[threads_per_threadgroup]]) {
  const uint me = place.x;
  const uint threads = group.x;
  const ulong plane = ulong(gid.z) * s.in_h * s.in_w;
  const uint tall = uint(count_h[gid.y]);
  const uint wide = uint(count_w[gid.x]);
  float best = -INFINITY;
  int at = -1;
  for (uint k = me; k < tall * wide; k += threads) {
    const int position = index_h[gid.y * s.width_h + k / wide] * int(s.in_w) + index_w[gid.x * s.width_w + k % wide];
    const float value = x[plane + uint(position)];
    if (at < 0 || beats(value, position, best, at)) {
      best = value;
      at = position;
    }
  }
  part[me] = best;
  part_at[me] = at;
  threadgroup_barrier(mem_flags::mem_threadgroup);
  if (me == 0) {
    for (uint t = 1; t < threads; ++t) {
      if (part_at[t] >= 0 && (at < 0 || beats(part[t], part_at[t], best, at))) {
        best = part[t];
        at = part_at[t];
      }
    }
    const ulong to = (ulong(gid.z) * s.out_h + gid.y) * s.out_w + gid.x;
    y[to] = best;
    arg[to] = at;
  }
}

// The gradient of window_max: x and arg are on the output side of that pass, and the taps are its taps transposed, so
// that for an input position they list the outputs that looked at it.
kernel void window_collect_f32(const device float* x [[buffer(0)]], device float* y [[buffer(1)]], WINDOW_TAPS,
                               const device int* arg [[buffer(4)]], uint3 gid [[thread_position_in_grid]]) {
  const int position = int(gid.y * s.out_w + gid.x);
  const ulong plane = ulong(gid.z) * s.in_h * s.in_w;
  float sum = 0.0f;
  for (int i = 0; i < count_h[gid.y]; ++i) {
    const ulong row = plane + ulong(index_h[gid.y * s.width_h + uint(i)]) * s.in_w;
    for (int j = 0; j < count_w[gid.x]; ++j) {
      const ulong from = row + uint(index_w[gid.x * s.width_w + uint(j)]);
      if (arg[from] == position) sum += x[from];
    }
  }
  y[(ulong(gid.z) * s.out_h + gid.y) * s.out_w + gid.x] = sum;
}

#define WINDOW_COPY(NAME, T)                                                                                \
  kernel void NAME(const device T* x [[buffer(0)]], device T* y [[buffer(1)]], WINDOW_TAPS,                  \
                   constant T& fill [[buffer(4)]], uint3 gid [[thread_position_in_grid]]) {                  \
    const ulong to = (ulong(gid.z) * s.out_h + gid.y) * s.out_w + gid.x;                                     \
    if (count_h[gid.y] == 0 || count_w[gid.x] == 0) {                                                        \
      y[to] = fill;                                                                                          \
      return;                                                                                                \
    }                                                                                                        \
    y[to] = x[(ulong(gid.z) * s.in_h + uint(index_h[gid.y * s.width_h])) * s.in_w +                          \
              uint(index_w[gid.x * s.width_w])];                                                             \
  }
WINDOW_COPY(window_copy_1, uchar)
WINDOW_COPY(window_copy_2, ushort)
WINDOW_COPY(window_copy_4, uint)
WINDOW_COPY(window_copy_8, uint2)
)metal";

struct WindowHost {
  std::uint32_t in_h;
  std::uint32_t in_w;
  std::uint32_t out_h;
  std::uint32_t out_w;
  std::uint32_t width_h;
  std::uint32_t width_w;
};

struct ShapeHost {
  std::uint32_t in;
  std::uint32_t out;
  std::uint32_t inner;
  std::uint32_t width;
  std::int32_t precision;
};

// The compiled kernel of that name; the library is compiled on first use.
id<MTLComputePipelineState> pipeline(const char* name) {
  static std::mutex guard;
  static id<MTLLibrary> library = nil;
  static NSMutableDictionary<NSString*, id<MTLComputePipelineState>>* made = nil;
  const std::lock_guard<std::mutex> lock(guard);
  PLUSS_CHECK(runtime::runtime_available(), std::string("pluss::ai: MPS is unavailable: ") + runtime::runtime_error_cstr());
  id<MTLDevice> device = runtime::shared_device_mm();
  NSError* error = nil;
  if (library == nil) {
    MTLCompileOptions* options = [MTLCompileOptions new];
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    options.fastMathEnabled = NO;  // sums in the order written, as on the CPU
#pragma clang diagnostic pop
    library = [device newLibraryWithSource:[NSString stringWithUTF8String:kSource] options:options error:&error];
    PLUSS_CHECK(library != nil, std::string("pluss::ai: could not compile the Metal kernels: ") +
                                    (error ? error.localizedDescription.UTF8String : "unknown error"));
    made = [NSMutableDictionary new];
  }
  NSString* key = [NSString stringWithUTF8String:name];
  id<MTLComputePipelineState> state = made[key];
  if (state == nil) {
    state = [device newComputePipelineStateWithFunction:[library newFunctionWithName:key] error:&error];
    PLUSS_CHECK(state != nil, std::string("pluss::ai: could not prepare the Metal kernel ") + name);
    made[key] = state;
  }
  return state;
}

// Runs one kernel over [inner, out, outer]. `extra` binds buffer 4: the weights, or the fill value.
template <class W, class Extra>
void dispatch(const char* name, const Series& source, Series& target, Axis axis, const Taps<W>& taps, int precision,
              Extra&& extra, Series* also_written = nullptr) {
  @autoreleasepool {
    id<MTLComputePipelineState> state = pipeline(name);
    id<MTLDevice> device = runtime::shared_device_mm();
    const std::size_t item = static_cast<std::size_t>(source.itemsize());
    const ::pluss::codem::native::mps::Bound x = runtime::bind_read_mm(source, static_cast<std::size_t>(source.numel()) * item);
    const ::pluss::codem::native::mps::Bound y = runtime::bind_write_mm(target, static_cast<std::size_t>(target.numel()) * item);
    id<MTLBuffer> count = [device newBufferWithBytes:taps.count.data()
                                              length:taps.count.size() * sizeof(std::int32_t)
                                             options:MTLResourceStorageModeShared];
    id<MTLBuffer> index = [device newBufferWithBytes:taps.index.data()
                                              length:taps.index.size() * sizeof(std::int32_t)
                                             options:MTLResourceStorageModeShared];
    const ShapeHost shape{static_cast<std::uint32_t>(axis.in), static_cast<std::uint32_t>(taps.out),
                          static_cast<std::uint32_t>(axis.inner), static_cast<std::uint32_t>(taps.width), precision};
    id<MTLCommandBuffer> commands = runtime::create_command_buffer_mm(runtime::shared_queue_mm());
    id<MTLComputeCommandEncoder> encoder = runtime::create_compute_encoder_mm(commands);
    PLUSS_CHECK(x.buffer != nil && y.buffer != nil && count != nil && index != nil && encoder != nil,
                "pluss::ai: could not set up a Metal pass");
    [encoder setComputePipelineState:state];
    set_buffer(encoder, x, 0);
    set_buffer(encoder, y, 1);
    [encoder setBuffer:count offset:0 atIndex:2];
    [encoder setBuffer:index offset:0 atIndex:3];
    extra(device, encoder);
    [encoder setBytes:&shape length:sizeof(shape) atIndex:5];
    // A threadgroup takes what it can of each dimension in turn, so that it stays full when the first ones are narrow
    // (a pass along the width has inner == 1, and pooling to one value also has one output).
    const MTLSize grid = MTLSizeMake(static_cast<NSUInteger>(axis.inner), static_cast<NSUInteger>(taps.out),
                                     static_cast<NSUInteger>(axis.outer));
    NSUInteger room = state.maxTotalThreadsPerThreadgroup;
    const auto take = [&](NSUInteger extent) {
      const NSUInteger n = std::max<NSUInteger>(1, std::min(extent, room));
      room /= n;
      return n;
    };
    const NSUInteger wide = take(grid.width);
    const NSUInteger tall = take(grid.height);
    const NSUInteger deep = take(grid.depth);
    [encoder dispatchThreads:grid threadsPerThreadgroup:MTLSizeMake(wide, tall, deep)];
    [encoder endEncoding];
    runtime::submit_command_buffer_mm(commands, target.numel());
    runtime::device_wrote_mm(target, commands);
    if (also_written) runtime::device_wrote_mm(*also_written, commands);
  }
}

id<MTLBuffer> shared_copy(id<MTLDevice> device, const void* values, std::size_t bytes) {
  return [device newBufferWithBytes:values length:std::max<std::size_t>(bytes, 4) options:MTLResourceStorageModeShared];
}

// Threads of a threadgroup that shares the window of one output.
constexpr NSUInteger kGroupThreads = 256;

// Runs a window kernel over [out_w, out_h, planes] for source [planes, in_h, in_w]. `extra` binds buffers 4 and 7;
// `grouped` gives each output a threadgroup of its own, with `part_bytes` per thread in each of its shared arrays.
template <class Extra>
void window_dispatch(const char* name, const Series& source, Series& target, std::int64_t in_h, std::int64_t in_w,
                     const Taps<float>& down, const Taps<float>& across, bool grouped, int shared_arrays,
                     Extra&& extra, Series* also_written = nullptr) {
  @autoreleasepool {
    id<MTLComputePipelineState> state = pipeline(name);
    id<MTLDevice> device = runtime::shared_device_mm();
    const std::size_t item = static_cast<std::size_t>(source.itemsize());
    const ::pluss::codem::native::mps::Bound x = runtime::bind_read_mm(source, static_cast<std::size_t>(source.numel()) * item);
    const ::pluss::codem::native::mps::Bound y = runtime::bind_write_mm(target, static_cast<std::size_t>(target.numel()) * item);
    const WindowHost shape{static_cast<std::uint32_t>(in_h), static_cast<std::uint32_t>(in_w),
                           static_cast<std::uint32_t>(down.out), static_cast<std::uint32_t>(across.out),
                           static_cast<std::uint32_t>(down.width), static_cast<std::uint32_t>(across.width)};
    const std::int64_t planes = target.numel() / (down.out * across.out);
    id<MTLCommandBuffer> commands = runtime::create_command_buffer_mm(runtime::shared_queue_mm());
    id<MTLComputeCommandEncoder> encoder = runtime::create_compute_encoder_mm(commands);
    PLUSS_CHECK(x.buffer != nil && y.buffer != nil && encoder != nil, "pluss::ai: could not set up a Metal pass");
    [encoder setComputePipelineState:state];
    set_buffer(encoder, x, 0);
    set_buffer(encoder, y, 1);
    [encoder setBuffer:shared_copy(device, down.count.data(), down.count.size() * sizeof(std::int32_t)) offset:0 atIndex:2];
    [encoder setBuffer:shared_copy(device, down.index.data(), down.index.size() * sizeof(std::int32_t)) offset:0 atIndex:3];
    [encoder setBuffer:shared_copy(device, across.count.data(), across.count.size() * sizeof(std::int32_t)) offset:0 atIndex:5];
    [encoder setBuffer:shared_copy(device, across.index.data(), across.index.size() * sizeof(std::int32_t)) offset:0 atIndex:6];
    extra(device, encoder);
    [encoder setBytes:&shape length:sizeof(shape) atIndex:8];
    const MTLSize grid = MTLSizeMake(static_cast<NSUInteger>(across.out), static_cast<NSUInteger>(down.out),
                                     static_cast<NSUInteger>(planes));
    if (grouped) {
      const NSUInteger threads = std::min<NSUInteger>(kGroupThreads, state.maxTotalThreadsPerThreadgroup);
      for (int i = 0; i < shared_arrays; ++i) [encoder setThreadgroupMemoryLength:threads * 4 atIndex:i];
      [encoder dispatchThreadgroups:grid threadsPerThreadgroup:MTLSizeMake(threads, 1, 1)];
    } else {
      NSUInteger room = state.maxTotalThreadsPerThreadgroup;
      const auto take = [&](NSUInteger extent) {
        const NSUInteger n = std::max<NSUInteger>(1, std::min(extent, room));
        room /= n;
        return n;
      };
      const NSUInteger wide = take(grid.width);
      const NSUInteger tall = take(grid.height);
      const NSUInteger deep = take(grid.depth);
      [encoder dispatchThreads:grid threadsPerThreadgroup:MTLSizeMake(wide, tall, deep)];
    }
    [encoder endEncoding];
    runtime::submit_command_buffer_mm(commands, target.numel());
    runtime::device_wrote_mm(target, commands);
    if (also_written) runtime::device_wrote_mm(*also_written, commands);
  }
}

void bind_weights(id<MTLDevice> device, id<MTLComputeCommandEncoder> encoder, const Taps<float>& down,
                  const Taps<float>& across) {
  [encoder setBuffer:shared_copy(device, down.weight.data(), down.weight.size() * sizeof(float)) offset:0 atIndex:4];
  [encoder setBuffer:shared_copy(device, across.weight.data(), across.weight.size() * sizeof(float)) offset:0 atIndex:7];
}

}  // namespace

void weigh_window(const Series& source, Series& target, std::int64_t in_h, std::int64_t in_w, const Taps<float>& down,
                  const Taps<float>& across, bool grouped) {
  window_dispatch(grouped ? "window_grouped_f32" : "window_f32", source, target, in_h, in_w, down, across, grouped, 1,
                  [&](id<MTLDevice> device, id<MTLComputeCommandEncoder> encoder) {
                    bind_weights(device, encoder, down, across);
                  });
}

void max_window(const Series& source, Series& target, Series& arg, std::int64_t in_h, std::int64_t in_w,
                const Taps<float>& down, const Taps<float>& across, bool grouped) {
  window_dispatch(
      grouped ? "window_max_grouped_f32" : "window_max_f32", source, target, in_h, in_w, down, across, grouped, 2,
      [&](id<MTLDevice> device, id<MTLComputeCommandEncoder> encoder) {
        set_buffer(encoder, runtime::bind_write_mm(arg, static_cast<std::size_t>(arg.numel()) * 4), 4);
      },
      &arg);
}

void collect_window(const Series& source, const Series& arg, Series& target, std::int64_t out_h, std::int64_t out_w,
                    const Taps<float>& down, const Taps<float>& across) {
  window_dispatch("window_collect_f32", source, target, out_h, out_w, down, across, false, 0,
                  [&](id<MTLDevice> device, id<MTLComputeCommandEncoder> encoder) {
                    set_buffer(encoder, runtime::bind_read_mm(
                                           arg, static_cast<std::size_t>(arg.numel()) * 4), 4);
                  });
}

void copy_window(const Series& source, Series& target, std::int64_t in_h, std::int64_t in_w, const Taps<float>& down,
                 const Taps<float>& across, const std::byte* fill) {
  const std::size_t item = static_cast<std::size_t>(source.itemsize());
  PLUSS_CHECK(item == 1 || item == 2 || item == 4 || item == 8, "pluss::ai: unsupported element size on MPS");
  const std::string name = "window_copy_" + std::to_string(item);
  window_dispatch(name.c_str(), source, target, in_h, in_w, down, across, false, 0,
                  [&](id<MTLDevice>, id<MTLComputeCommandEncoder> encoder) { [encoder setBytes:fill length:item atIndex:4]; });
}

template <class W>
void weigh(const Series& source, Series& target, Axis axis, const Taps<W>& taps, int precision) {
  if constexpr (std::is_same_v<W, double>) {
    PLUSS_FAIL("pluss::ai: MPS has no Float64");
  } else {
    dispatch(std::is_same_v<W, float> ? "weigh_f32" : "weigh_u8", source, target, axis, taps, precision,
             [&](id<MTLDevice> device, id<MTLComputeCommandEncoder> encoder) {
               [encoder setBuffer:[device newBufferWithBytes:taps.weight.data()
                                                      length:taps.weight.size() * sizeof(W)
                                                     options:MTLResourceStorageModeShared]
                           offset:0
                          atIndex:4];
             });
  }
}

template void weigh<float>(const Series&, Series&, Axis, const Taps<float>&, int);
template void weigh<double>(const Series&, Series&, Axis, const Taps<double>&, int);
template void weigh<std::int16_t>(const Series&, Series&, Axis, const Taps<std::int16_t>&, int);

void copy(const Series& source, Series& target, Axis axis, const Taps<float>& taps, const std::byte* fill) {
  const std::size_t item = static_cast<std::size_t>(source.itemsize());
  PLUSS_CHECK(item == 1 || item == 2 || item == 4 || item == 8, "pluss::ai: unsupported element size on MPS");
  const std::string name = "copy_" + std::to_string(item);
  dispatch(name.c_str(), source, target, axis, taps, 0, [&](id<MTLDevice>, id<MTLComputeCommandEncoder> encoder) {
    [encoder setBytes:fill length:item atIndex:4];
  });
}

void max(const Series& source, Series& target, Series& arg, Axis axis, const Taps<float>& taps) {
  PLUSS_CHECK(source.scalar_type() == ::pluss::codem::ScalarType::Float32, "pluss::ai: MPS has no Float64");
  dispatch("max_f32", source, target, axis, taps, 0,
           [&](id<MTLDevice> device, id<MTLComputeCommandEncoder> encoder) {
             set_buffer(encoder, runtime::bind_write_mm(
                                    arg, static_cast<std::size_t>(arg.numel()) * sizeof(std::int32_t)), 4);
           },
           &arg);
}

void collect(const Series& source, const Series& arg, Series& target, Axis axis, const Taps<float>& back) {
  PLUSS_CHECK(source.scalar_type() == ::pluss::codem::ScalarType::Float32, "pluss::ai: MPS has no Float64");
  dispatch("collect_f32", source, target, axis, back, 0,
           [&](id<MTLDevice> device, id<MTLComputeCommandEncoder> encoder) {
             set_buffer(encoder, runtime::bind_read_mm(
                                    arg, static_cast<std::size_t>(arg.numel()) * sizeof(std::int32_t)), 4);
           });
}

}  // namespace pluss::ai::detail::plane::mps

#endif
