#include "CodeM/native/mps/Gather.h"
#include "CodeM/native/mps/BufferCacheMM.h"

#include "CodeM/core/Errors.h"
#include <pluss/detail/result_read.h>

#include <Foundation/Foundation.h>
#include <Metal/Metal.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>

namespace pluss::codem::native::mps {
namespace {

constexpr std::size_t kMaxRank = 8;

constexpr const char* kShaderSrc = R"metal(
#include <metal_stdlib>
using namespace metal;

constant uint kMaxRank = 8;

struct GatherMeta {
  uint dim;
  uint ndim;
  ulong out_sizes[kMaxRank];
  ulong in_sizes[kMaxRank];
  ulong in_strides[kMaxRank];
  ulong idx_strides[kMaxRank];
};

struct Complex64 {
  float re;
  float im;
};

kernel void gather_f32_i64(
    const device float* in [[buffer(0)]],
    const device long* index [[buffer(1)]],
    device float* out [[buffer(2)]],
    constant GatherMeta& meta [[buffer(3)]],
    uint gid [[thread_position_in_grid]]) {
  ulong rem = static_cast<ulong>(gid);
  ulong in_off = 0;
  ulong idx_off = 0;
  for (int d = static_cast<int>(meta.ndim) - 1; d >= 0; --d) {
    const ulong sz = meta.out_sizes[d];
    const ulong i = (sz == 0) ? 0 : (rem % sz);
    rem = (sz == 0) ? 0 : (rem / sz);
    idx_off += i * meta.idx_strides[d];
    if (static_cast<uint>(d) != meta.dim) {
      in_off += i * meta.in_strides[d];
    }
  }

  long pick = index[idx_off];
  const long dim_sz = static_cast<long>(meta.in_sizes[meta.dim]);
  if (pick < 0) {
    pick += dim_sz;
  }
  if (pick < 0 || pick >= dim_sz) {
    out[gid] = 0.0f;
    return;
  }
  in_off += static_cast<ulong>(pick) * meta.in_strides[meta.dim];
  out[gid] = in[in_off];
}

kernel void gather_c64_i64(
    const device Complex64* in [[buffer(0)]],
    const device long* index [[buffer(1)]],
    device Complex64* out [[buffer(2)]],
    constant GatherMeta& meta [[buffer(3)]],
    uint gid [[thread_position_in_grid]]) {
  ulong rem = static_cast<ulong>(gid);
  ulong in_off = 0;
  ulong idx_off = 0;
  for (int d = static_cast<int>(meta.ndim) - 1; d >= 0; --d) {
    const ulong sz = meta.out_sizes[d];
    const ulong i = (sz == 0) ? 0 : (rem % sz);
    rem = (sz == 0) ? 0 : (rem / sz);
    idx_off += i * meta.idx_strides[d];
    if (static_cast<uint>(d) != meta.dim) {
      in_off += i * meta.in_strides[d];
    }
  }

  long pick = index[idx_off];
  const long dim_sz = static_cast<long>(meta.in_sizes[meta.dim]);
  if (pick < 0) {
    pick += dim_sz;
  }
  if (pick < 0 || pick >= dim_sz) {
    out[gid] = Complex64{0.0f, 0.0f};
    return;
  }
  in_off += static_cast<ulong>(pick) * meta.in_strides[meta.dim];
  out[gid] = in[in_off];
}

kernel void gather_i64_i64(
    const device long* in [[buffer(0)]],
    const device long* index [[buffer(1)]],
    device long* out [[buffer(2)]],
    constant GatherMeta& meta [[buffer(3)]],
    uint gid [[thread_position_in_grid]]) {
  ulong rem = static_cast<ulong>(gid);
  ulong in_off = 0;
  ulong idx_off = 0;
  for (int d = static_cast<int>(meta.ndim) - 1; d >= 0; --d) {
    const ulong sz = meta.out_sizes[d];
    const ulong i = (sz == 0) ? 0 : (rem % sz);
    rem = (sz == 0) ? 0 : (rem / sz);
    idx_off += i * meta.idx_strides[d];
    if (static_cast<uint>(d) != meta.dim) {
      in_off += i * meta.in_strides[d];
    }
  }

  long pick = index[idx_off];
  const long dim_sz = static_cast<long>(meta.in_sizes[meta.dim]);
  if (pick < 0) {
    pick += dim_sz;
  }
  if (pick < 0 || pick >= dim_sz) {
    out[gid] = static_cast<long>(0);
    return;
  }
  in_off += static_cast<ulong>(pick) * meta.in_strides[meta.dim];
  out[gid] = in[in_off];
}

kernel void gather_i32_i64(
    const device int* in [[buffer(0)]],
    const device long* index [[buffer(1)]],
    device int* out [[buffer(2)]],
    constant GatherMeta& meta [[buffer(3)]],
    uint gid [[thread_position_in_grid]]) {
  ulong rem = static_cast<ulong>(gid);
  ulong in_off = 0;
  ulong idx_off = 0;
  for (int d = static_cast<int>(meta.ndim) - 1; d >= 0; --d) {
    const ulong sz = meta.out_sizes[d];
    const ulong i = (sz == 0) ? 0 : (rem % sz);
    rem = (sz == 0) ? 0 : (rem / sz);
    idx_off += i * meta.idx_strides[d];
    if (static_cast<uint>(d) != meta.dim) {
      in_off += i * meta.in_strides[d];
    }
  }

  long pick = index[idx_off];
  const long dim_sz = static_cast<long>(meta.in_sizes[meta.dim]);
  if (pick < 0) {
    pick += dim_sz;
  }
  if (pick < 0 || pick >= dim_sz) {
    out[gid] = static_cast<int>(0);
    return;
  }
  in_off += static_cast<ulong>(pick) * meta.in_strides[meta.dim];
  out[gid] = in[in_off];
}
)metal";

struct GatherMetaHost {
  std::uint32_t dim{0};
  std::uint32_t ndim{0};
  std::array<std::uint64_t, kMaxRank> out_sizes{};
  std::array<std::uint64_t, kMaxRank> in_sizes{};
  std::array<std::uint64_t, kMaxRank> in_strides{};
  std::array<std::uint64_t, kMaxRank> idx_strides{};
};

struct Context {
  bool ready{false};
  id<MTLDevice> device{nil};
  id<MTLCommandQueue> queue{nil};
  id<MTLLibrary> library{nil};
  id<MTLComputePipelineState> gather_f32_i64{nil};
  id<MTLComputePipelineState> gather_c64_i64{nil};
  id<MTLComputePipelineState> gather_i64_i64{nil};
  id<MTLComputePipelineState> gather_i32_i64{nil};
  std::string error{};
};

[[noreturn]] void fail_(const std::string& msg) {
  throw_error(msg);
}

std::int64_t normalize_dim_(std::int64_t dim, std::int64_t nd, const char* op) {
  if (dim < 0) dim += nd;
  if (dim < 0 || dim >= nd) {
    fail_(std::string(op) + ": dim out of range");
  }
  return dim;
}

Context& ctx_() {
  static Context ctx;
  static std::once_flag once;
  std::call_once(once, [&]() {
    @autoreleasepool {
      ctx.device = shared_device_mm();
      if (ctx.device == nil) {
        ctx.error = "MPS gather init failed: ";
        ctx.error += runtime_error_cstr();
        return;
      }
      ctx.queue = shared_queue_mm();
      if (ctx.queue == nil) {
        ctx.error = "MPS gather init failed: no shared Metal command queue";
        return;
      }

      NSError* err = nil;
      NSString* src = [NSString stringWithUTF8String:kShaderSrc];
      ctx.library = [ctx.device newLibraryWithSource:src options:nil error:&err];
      if (ctx.library == nil) {
        ctx.error = "MPS gather init failed: shader compile error";
        if (err != nil && err.localizedDescription != nil) {
          ctx.error += ": ";
          ctx.error += std::string([err.localizedDescription UTF8String]);
        }
        return;
      }

      NSError* p_err = nil;
      id<MTLFunction> fn = [ctx.library newFunctionWithName:@"gather_f32_i64"];
      if (fn == nil) {
        ctx.error = "MPS gather init failed: missing kernel gather_f32_i64";
        return;
      }
      ctx.gather_f32_i64 = [ctx.device newComputePipelineStateWithFunction:fn error:&p_err];
      if (ctx.gather_f32_i64 == nil) {
        ctx.error = "MPS gather init failed: pipeline creation error";
        if (p_err != nil && p_err.localizedDescription != nil) {
          ctx.error += ": ";
          ctx.error += std::string([p_err.localizedDescription UTF8String]);
        }
        return;
      }
      NSError* p_err_c64 = nil;
      id<MTLFunction> fn_c64 = [ctx.library newFunctionWithName:@"gather_c64_i64"];
      if (fn_c64 == nil) {
        ctx.error = "MPS gather init failed: missing kernel gather_c64_i64";
        return;
      }
      ctx.gather_c64_i64 = [ctx.device newComputePipelineStateWithFunction:fn_c64 error:&p_err_c64];
      if (ctx.gather_c64_i64 == nil) {
        ctx.error = "MPS gather init failed: pipeline creation error";
        if (p_err_c64 != nil && p_err_c64.localizedDescription != nil) {
          ctx.error += ": ";
          ctx.error += std::string([p_err_c64.localizedDescription UTF8String]);
        }
        return;
      }
      NSError* p_err_i64 = nil;
      id<MTLFunction> fn_i64 = [ctx.library newFunctionWithName:@"gather_i64_i64"];
      if (fn_i64 == nil) {
        ctx.error = "MPS gather init failed: missing kernel gather_i64_i64";
        return;
      }
      ctx.gather_i64_i64 = [ctx.device newComputePipelineStateWithFunction:fn_i64 error:&p_err_i64];
      if (ctx.gather_i64_i64 == nil) {
        ctx.error = "MPS gather init failed: pipeline creation error";
        if (p_err_i64 != nil && p_err_i64.localizedDescription != nil) {
          ctx.error += ": ";
          ctx.error += std::string([p_err_i64.localizedDescription UTF8String]);
        }
        return;
      }
      NSError* p_err_i32 = nil;
      id<MTLFunction> fn_i32 = [ctx.library newFunctionWithName:@"gather_i32_i64"];
      if (fn_i32 == nil) {
        ctx.error = "MPS gather init failed: missing kernel gather_i32_i64";
        return;
      }
      ctx.gather_i32_i64 = [ctx.device newComputePipelineStateWithFunction:fn_i32 error:&p_err_i32];
      if (ctx.gather_i32_i64 == nil) {
        ctx.error = "MPS gather init failed: pipeline creation error";
        if (p_err_i32 != nil && p_err_i32.localizedDescription != nil) {
          ctx.error += ": ";
          ctx.error += std::string([p_err_i32.localizedDescription UTF8String]);
        }
        return;
      }
      ctx.ready = true;
    }
  });
  return ctx;
}

void validate_inputs_(const Series& input, const Series& index, const Series& out, std::int64_t dim, GatherMetaHost& meta) {
  if (!input.defined() || !index.defined() || !out.defined()) {
    fail_("mps::gather: undefined Series");
  }
  if (input.platform() != Platform::MPS || index.platform() != Platform::MPS || out.platform() != Platform::MPS) {
    fail_("mps::gather: expected MPS Series");
  }
  if (!input.is_contiguous() || !index.is_contiguous() || !out.is_contiguous()) {
    fail_("mps::gather: requires contiguous Series");
  }
  if (input.scalar_type() != out.scalar_type()) {
    fail_("mps::gather: input/output dtype mismatch");
  }
  if (input.scalar_type() != ScalarType::Float32 &&
      input.scalar_type() != ScalarType::Complex64 &&
      input.scalar_type() != ScalarType::Int64 &&
      input.scalar_type() != ScalarType::Int32) {
    fail_("mps::gather: only float32/complex64/int32/int64 input/output supported on current MPS path");
  }
  if (index.scalar_type() != ScalarType::Int64) {
    fail_("mps::gather: index must be int64");
  }

  const auto in_sizes = input.sizes();
  const auto idx_sizes = index.sizes();
  const auto out_sizes = out.sizes();
  const auto in_strides = input.strides();
  const auto idx_strides = index.strides();
  if (in_sizes.size() != idx_sizes.size() || idx_sizes.size() != out_sizes.size()) {
    fail_("mps::gather: rank mismatch");
  }
  if (in_sizes.size() > kMaxRank) {
    fail_("mps::gather: rank > 8 unsupported on current MPS path");
  }
  if (in_sizes.size() != in_strides.size() || idx_sizes.size() != idx_strides.size()) {
    fail_("mps::gather: invalid sizes/strides");
  }

  const auto nd = static_cast<std::int64_t>(in_sizes.size());
  const auto d = normalize_dim_(dim, nd, "mps::gather");
  for (std::int64_t i = 0; i < nd; ++i) {
    if (i != d && idx_sizes[static_cast<std::size_t>(i)] > in_sizes[static_cast<std::size_t>(i)]) {
      fail_("mps::gather: index may not be larger than input except at dim");
    }
    if (out_sizes[static_cast<std::size_t>(i)] != idx_sizes[static_cast<std::size_t>(i)]) {
      fail_("mps::gather: output shape mismatch");
    }
  }

  if (!index_in_range(index, in_sizes[static_cast<std::size_t>(d)])) {
    fail_("mps::gather: index out of range");
  }

  meta.dim = static_cast<std::uint32_t>(d);
  meta.ndim = static_cast<std::uint32_t>(in_sizes.size());
  meta.out_sizes.fill(1);
  meta.in_sizes.fill(1);
  meta.in_strides.fill(0);
  meta.idx_strides.fill(0);
  for (std::size_t i = 0; i < in_sizes.size(); ++i) {
    if (in_sizes[i] < 0 || out_sizes[i] < 0 || in_strides[i] < 0 || idx_strides[i] < 0) {
      fail_("mps::gather: negative size/stride unsupported");
    }
    meta.out_sizes[i] = static_cast<std::uint64_t>(out_sizes[i]);
    meta.in_sizes[i] = static_cast<std::uint64_t>(in_sizes[i]);
    meta.in_strides[i] = static_cast<std::uint64_t>(in_strides[i]);
    meta.idx_strides[i] = static_cast<std::uint64_t>(idx_strides[i]);
  }
}

} // namespace

bool supports_gather(ScalarType input_dt, ScalarType index_dt) noexcept {
  return (input_dt == ScalarType::Float32 || input_dt == ScalarType::Complex64 ||
          input_dt == ScalarType::Int64 || input_dt == ScalarType::Int32) &&
      index_dt == ScalarType::Int64;
}

void gather(const Series& input, std::int64_t dim, const Series& index, Series& out) {
  auto& c = ctx_();
  if (!c.ready) {
    fail_("mps::gather: backend unavailable (" + c.error + ")");
  }
  GatherMetaHost meta;
  validate_inputs_(input, index, out, dim, meta);

  if (out.numel() == 0) {
    return;
  }

  @autoreleasepool {
    const ScalarType input_dt = input.scalar_type();
    std::size_t elem_bytes = sizeof(std::int64_t);
    if (input_dt == ScalarType::Float32) {
      elem_bytes = sizeof(float);
    } else if (input_dt == ScalarType::Complex64) {
      elem_bytes = sizeof(float) * 2;
    } else if (input_dt == ScalarType::Int32) {
      elem_bytes = sizeof(std::int32_t);
    }
    const std::size_t in_bytes = static_cast<std::size_t>(input.numel()) * elem_bytes;
    const std::size_t idx_bytes = static_cast<std::size_t>(index.numel()) * sizeof(std::int64_t);
    const std::size_t out_bytes = static_cast<std::size_t>(out.numel()) * elem_bytes;
    const Bound in_buf = bind_read_mm(input, in_bytes);
    const Bound idx_buf = bind_read_mm(index, idx_bytes);
    const Bound out_buf = bind_write_mm(out, out_bytes);
    if (in_buf.buffer == nil || idx_buf.buffer == nil || out_buf.buffer == nil) {
      fail_("mps::gather: failed to allocate Metal buffers");
    }

    id<MTLCommandBuffer> cb = create_command_buffer_mm(c.queue);
    if (cb == nil) {
      fail_("mps::gather: failed to create command buffer");
    }
    id<MTLComputeCommandEncoder> enc = create_compute_encoder_mm(cb);
    if (enc == nil) {
      fail_("mps::gather: failed to create compute encoder");
    }
    id<MTLComputePipelineState> pipeline = c.gather_i64_i64;
    if (input_dt == ScalarType::Float32) {
      pipeline = c.gather_f32_i64;
    } else if (input_dt == ScalarType::Complex64) {
      pipeline = c.gather_c64_i64;
    } else if (input_dt == ScalarType::Int32) {
      pipeline = c.gather_i32_i64;
    }
    [enc setComputePipelineState:pipeline];
    set_buffer(enc, in_buf, 0);
    set_buffer(enc, idx_buf, 1);
    set_buffer(enc, out_buf, 2);
    [enc setBytes:&meta length:sizeof(meta) atIndex:3];

    const NSUInteger grid_n = static_cast<NSUInteger>(out.numel());
    NSUInteger tg = pipeline.maxTotalThreadsPerThreadgroup;
    if (tg == 0) tg = 64;
    tg = std::min<NSUInteger>(tg, 256);
    [enc dispatchThreads:MTLSizeMake(grid_n, 1, 1) threadsPerThreadgroup:MTLSizeMake(tg, 1, 1)];
    [enc endEncoding];
    submit_command_buffer_mm(cb, out.numel());
    device_wrote_mm(out, cb);
  }
}

namespace {

constexpr const char* kMoveSrc = R"metal(
#include <metal_stdlib>
using namespace metal;

struct FlipShape { uint n; uint inner; };
struct StrideShape { uint rank; uint sizes[8]; uint strides[8]; };

#define MOVE_KERNELS(BYTES, T)                                                                            \
  kernel void flip_##BYTES(const device T* in [[buffer(0)]], device T* out [[buffer(1)]],                  \
                           constant FlipShape& s [[buffer(2)]], uint gid [[thread_position_in_grid]]) {    \
    const uint i = (gid / s.inner) % s.n;                                                                  \
    out[gid] = in[gid + (s.n - 1 - 2 * i) * s.inner];                                                      \
  }                                                                                                        \
  kernel void strided_##BYTES(const device T* in [[buffer(0)]], device T* out [[buffer(1)]],               \
                              constant StrideShape& s [[buffer(2)]], uint gid [[thread_position_in_grid]]) {\
    uint rest = gid;                                                                                       \
    uint from = 0;                                                                                         \
    for (uint d = s.rank; d-- > 0;) {                                                                      \
      from += (rest % s.sizes[d]) * s.strides[d];                                                          \
      rest /= s.sizes[d];                                                                                  \
    }                                                                                                      \
    out[gid] = in[from];                                                                                   \
  }                                                                                                        \
  kernel void place_##BYTES(const device T* in [[buffer(0)]], device T* out [[buffer(1)]],                 \
                            constant StrideShape& s [[buffer(2)]], uint gid [[thread_position_in_grid]]) { \
    uint rest = gid;                                                                                       \
    uint to = 0;                                                                                           \
    for (uint d = s.rank; d-- > 0;) {                                                                      \
      to += (rest % s.sizes[d]) * s.strides[d];                                                            \
      rest /= s.sizes[d];                                                                                  \
    }                                                                                                      \
    out[to] = in[gid];                                                                                     \
  }                                                                                                        \
  kernel void fill_##BYTES(device T* out [[buffer(0)]], constant T& value [[buffer(1)]],                   \
                           uint gid [[thread_position_in_grid]]) {                                         \
    out[gid] = value;                                                                                      \
  }
MOVE_KERNELS(1, uchar)
MOVE_KERNELS(2, ushort)
MOVE_KERNELS(4, uint)
MOVE_KERNELS(8, uint2)

// Sets the flag if an int64 index lies outside [-n, n).
kernel void indexrange_8(const device long* idx [[buffer(0)]], device atomic_uint* bad [[buffer(1)]],
                         constant long& n [[buffer(2)]], uint gid [[thread_position_in_grid]]) {
  const long v = idx[gid];
  if (v < -n || v >= n) atomic_store_explicit(bad, 1u, memory_order_relaxed);
}

kernel void bitand_8(const device long* a [[buffer(0)]], const device long* b [[buffer(1)]], device long* out [[buffer(2)]],
                     uint gid [[thread_position_in_grid]]) { out[gid] = a[gid] & b[gid]; }
kernel void bitor_8(const device long* a [[buffer(0)]], const device long* b [[buffer(1)]], device long* out [[buffer(2)]],
                    uint gid [[thread_position_in_grid]]) { out[gid] = a[gid] | b[gid]; }
kernel void bitxor_8(const device long* a [[buffer(0)]], const device long* b [[buffer(1)]], device long* out [[buffer(2)]],
                     uint gid [[thread_position_in_grid]]) { out[gid] = a[gid] ^ b[gid]; }
kernel void bitnot_8(const device long* a [[buffer(0)]], const device long* unused [[buffer(1)]], device long* out [[buffer(2)]],
                     uint gid [[thread_position_in_grid]]) { out[gid] = ~a[gid]; }

kernel void ramp_f32(device float* out [[buffer(0)]], constant float2& s [[buffer(1)]],
                     uint gid [[thread_position_in_grid]]) {
  out[gid] = s.x + float(gid) * s.y;
}
kernel void ramp_i64(device long* out [[buffer(0)]], constant long* s [[buffer(1)]],
                     uint gid [[thread_position_in_grid]]) {
  out[gid] = s[0] + long(gid) * s[1];
}
)metal";

constexpr std::int64_t kMostCopyRank = 8;            // the kernel's StrideShape
constexpr std::int64_t kMostPositions = 0xffffffffLL;  // the kernels count in 32 bits

id<MTLComputePipelineState> move_pipeline_(id<MTLDevice> device, const char* kind, std::size_t item) {
  static std::mutex guard;
  static NSMutableDictionary<NSString*, id<MTLComputePipelineState>>* made = nil;
  static id<MTLLibrary> library = nil;
  const std::lock_guard<std::mutex> lock(guard);
  NSError* error = nil;
  if (library == nil) {
    library = [device newLibraryWithSource:[NSString stringWithUTF8String:kMoveSrc] options:nil error:&error];
    if (library == nil) throw_error("mps: could not compile the data movement kernels");
    made = [NSMutableDictionary new];
  }
  NSString* name = [NSString stringWithFormat:@"%s_%zu", kind, item];
  if (std::string_view(kind) == "ramp") name = item == 0 ? @"ramp_f32" : @"ramp_i64";
  if (made[name] == nil) {
    id<MTLFunction> fn = [library newFunctionWithName:name];
    if (fn == nil) throw_error("mps: unsupported element size");
    made[name] = [device newComputePipelineStateWithFunction:fn error:&error];
    if (made[name] == nil) throw_error("mps: unsupported element size");
  }
  return made[name];
}

// The elements of storage a handle spans, from its first element to its last.
std::int64_t spanned_(const Series& s) {
  std::int64_t last = 0;
  for (std::int64_t d = 0; d < s.dim(); ++d) last += (s.size(d) - 1) * s.strides()[static_cast<std::size_t>(d)];
  return last + 1;
}

// One value of `out` per thread, read from `input` as the kernel and `shape` say.
void move_(const char* kind, const Series& input, std::size_t input_bytes, Series& out, const void* shape,
           std::size_t shape_bytes) {
  @autoreleasepool {
    id<MTLDevice> device = shared_device_mm();
    const std::size_t item = static_cast<std::size_t>(input.itemsize());
    id<MTLComputePipelineState> pipeline = move_pipeline_(device, kind, item);
    const Bound in_buf = bind_read_mm(input, input_bytes);
    const Bound out_buf =
        bind_write_mm(out, static_cast<std::size_t>(out.numel()) * item);
    id<MTLCommandBuffer> cb = create_command_buffer_mm(shared_queue_mm());
    id<MTLComputeCommandEncoder> enc = create_compute_encoder_mm(cb);
    if (in_buf.buffer == nil || out_buf.buffer == nil || enc == nil) throw_error("mps: failed to set up a data movement pass");
    [enc setComputePipelineState:pipeline];
    set_buffer(enc, in_buf, 0);
    set_buffer(enc, out_buf, 1);
    [enc setBytes:shape length:shape_bytes atIndex:2];
    [enc dispatchThreads:MTLSizeMake(static_cast<NSUInteger>(out.numel()), 1, 1)
        threadsPerThreadgroup:MTLSizeMake(pipeline.threadExecutionWidth, 1, 1)];
    [enc endEncoding];
    submit_command_buffer_mm(cb, out.numel());
    device_wrote_mm(out, cb);
  }
}

} // namespace

void flip(const Series& input, std::int64_t dim, Series& out) {
  if (out.numel() == 0) return;
  if (out.numel() > kMostPositions) throw_error("mps::flip: more than 2^32 elements");
  std::uint32_t shape[2] = {static_cast<std::uint32_t>(input.size(dim)), 1};
  for (std::int64_t d = dim + 1; d < input.dim(); ++d) shape[1] *= static_cast<std::uint32_t>(input.size(d));
  move_("flip", input, static_cast<std::size_t>(input.numel()) * static_cast<std::size_t>(input.itemsize()), out,
        shape, sizeof(shape));
}

bool supports_strided_copy(const Series& input) noexcept {
  const std::int64_t item = input.itemsize();
  if (item != 1 && item != 2 && item != 4 && item != 8) return false;
  if (input.dim() > kMostCopyRank || input.numel() == 0 || input.numel() > kMostPositions) return false;
  for (const auto stride : input.strides()) {
    if (stride < 0) return false;
  }
  return spanned_(input) <= kMostPositions;
}

void strided_copy(const Series& input, Series& out) {
  std::uint32_t shape[1 + 2 * kMostCopyRank] = {static_cast<std::uint32_t>(input.dim())};
  for (std::int64_t d = 0; d < input.dim(); ++d) {
    shape[1 + d] = static_cast<std::uint32_t>(input.size(d));
    shape[1 + kMostCopyRank + d] = static_cast<std::uint32_t>(input.strides()[static_cast<std::size_t>(d)]);
  }
  move_("strided", input, static_cast<std::size_t>(spanned_(input) * input.itemsize()), out, shape, sizeof(shape));
}

void strided_place(const Series& input, Series& out) {
  // `input` holds one value per element of `out`, in row-major order; they are written at out's own strides.
  if (out.numel() == 0) return;
  std::uint32_t shape[1 + 2 * kMostCopyRank] = {static_cast<std::uint32_t>(out.dim())};
  for (std::int64_t d = 0; d < out.dim(); ++d) {
    shape[1 + d] = static_cast<std::uint32_t>(out.size(d));
    shape[1 + kMostCopyRank + d] = static_cast<std::uint32_t>(out.strides()[static_cast<std::size_t>(d)]);
  }
  @autoreleasepool {
    const std::size_t item = static_cast<std::size_t>(out.itemsize());
    id<MTLComputePipelineState> pipeline = move_pipeline_(shared_device_mm(), "place", item);
    const Bound in_buf = bind_read_mm(input, static_cast<std::size_t>(input.numel()) * item);
    const Bound out_buf = bind_write_mm(out, static_cast<std::size_t>(spanned_(out)) * item);
    id<MTLCommandBuffer> cb = create_command_buffer_mm(shared_queue_mm());
    id<MTLComputeCommandEncoder> enc = create_compute_encoder_mm(cb);
    if (in_buf.buffer == nil || out_buf.buffer == nil || enc == nil) throw_error("mps: failed to set up a data movement pass");
    [enc setComputePipelineState:pipeline];
    set_buffer(enc, in_buf, 0);
    set_buffer(enc, out_buf, 1);
    [enc setBytes:shape length:sizeof(shape) atIndex:2];
    [enc dispatchThreads:MTLSizeMake(static_cast<NSUInteger>(out.numel()), 1, 1)
        threadsPerThreadgroup:MTLSizeMake(pipeline.threadExecutionWidth, 1, 1)];
    [enc endEncoding];
    submit_command_buffer_mm(cb, out.numel());
    device_wrote_mm(out, cb);
  }
}

namespace {

// One value per element of `out`, a contiguous Series, from a kernel that reads only the bytes given to it.
void generate_(const char* kind, std::size_t kind_item, Series& out, const void* bytes, std::size_t size) {
  if (out.numel() == 0) return;
  if (out.numel() > kMostPositions) throw_error("mps: more than 2^32 elements");
  @autoreleasepool {
    id<MTLComputePipelineState> pipeline = move_pipeline_(shared_device_mm(), kind, kind_item);
    const Bound out_buf = bind_write_mm(out, static_cast<std::size_t>(out.numel() * out.itemsize()));
    id<MTLCommandBuffer> cb = create_command_buffer_mm(shared_queue_mm());
    id<MTLComputeCommandEncoder> enc = create_compute_encoder_mm(cb);
    if (out_buf.buffer == nil || enc == nil) throw_error("mps: failed to set up a fill pass");
    [enc setComputePipelineState:pipeline];
    set_buffer(enc, out_buf, 0);
    [enc setBytes:bytes length:size atIndex:1];
    [enc dispatchThreads:MTLSizeMake(static_cast<NSUInteger>(out.numel()), 1, 1)
        threadsPerThreadgroup:MTLSizeMake(pipeline.threadExecutionWidth, 1, 1)];
    [enc endEncoding];
    submit_command_buffer_mm(cb, out.numel());
    device_wrote_mm(out, cb);
  }
}

} // namespace

void fill(Series& out, const void* value) {
  generate_("fill", static_cast<std::size_t>(out.itemsize()), out, value, static_cast<std::size_t>(out.itemsize()));
}

void ramp(Series& out, float start, float step) {
  const float terms[2] = {start, step};
  generate_("ramp", 0, out, terms, sizeof(terms));
}

void ramp(Series& out, std::int64_t start, std::int64_t step) {
  const std::int64_t terms[2] = {start, step};
  generate_("ramp", 1, out, terms, sizeof(terms));
}

namespace {

// A kernel over int64 values, one thread per element.
void dispatch_i64_(const char* kind, const Series& first, const Series* second, Series* out, Series* flag, std::int64_t size) {
  const std::int64_t n = first.numel();
  if (n == 0) return;
  if (n > kMostPositions) throw_error("mps: more than 2^32 elements");
  @autoreleasepool {
    id<MTLComputePipelineState> pipeline = move_pipeline_(shared_device_mm(), kind, 8);
    const std::size_t bytes = static_cast<std::size_t>(n) * sizeof(std::int64_t);
    const Bound one = bind_read_mm(first, bytes);
    const Bound two = second != nullptr ? bind_read_mm(*second, bytes) : one;
    const Bound result = out != nullptr ? bind_write_mm(*out, bytes) : bind_write_mm(*flag, sizeof(std::int32_t));
    id<MTLCommandBuffer> cb = create_command_buffer_mm(shared_queue_mm());
    id<MTLComputeCommandEncoder> enc = create_compute_encoder_mm(cb);
    if (one.buffer == nil || two.buffer == nil || result.buffer == nil || enc == nil) throw_error("mps: failed to set up an int64 pass");
    [enc setComputePipelineState:pipeline];
    set_buffer(enc, one, 0);
    if (flag != nullptr) {
      set_buffer(enc, result, 1);
      [enc setBytes:&size length:sizeof(size) atIndex:2];
    } else {
      set_buffer(enc, two, 1);
      set_buffer(enc, result, 2);
    }
    [enc dispatchThreads:MTLSizeMake(static_cast<NSUInteger>(n), 1, 1)
        threadsPerThreadgroup:MTLSizeMake(pipeline.threadExecutionWidth, 1, 1)];
    [enc endEncoding];
    submit_command_buffer_mm(cb, n);
    device_wrote_mm(out != nullptr ? *out : *flag, cb);
  }
}

} // namespace

bool index_in_range(const Series& index, std::int64_t size) {
  if (index.numel() == 0) return true;
  Series bad = pluss::codem::factory::zeros({1}, ScalarType::Int32, Platform::MPS);
  dispatch_i64_("indexrange", index, nullptr, nullptr, &bad, size);
  // One number comes back: whether any index was out of range.
  const ::pluss::detail::ResultRead reading;
  return bad.to(Platform::CPU).contiguous().host<std::int32_t>()[0] == 0;
}

void bitwise(const char* op, const Series& a, const Series& b, Series& out) { dispatch_i64_(op, a, &b, &out, nullptr, 0); }

} // namespace pluss::codem::native::mps
