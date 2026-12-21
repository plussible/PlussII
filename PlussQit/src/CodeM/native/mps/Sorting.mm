#include "CodeM/native/mps/Sorting.h"

#include "CodeM/core/Errors.h"
#include "CodeM/core/Series.h"
#include "CodeM/core/SeriesTape.h"
#include "CodeM/native/mps/BufferCache.h"
#include "CodeM/native/mps/BufferCacheMM.h"
#include "CodeM/native/mps/MPSRuntimeMM.h"

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace pluss::codem::native::mps {
namespace {

// Every value becomes an unsigned key that orders like the value (NaN last), and a position within its lane. A lane is
// sorted by (key, position), which has no ties, so the order is stable and the same for any split of the work: small
// tiles are sorted in threadgroup memory, then runs are merged by ranking each element in the run beside it. Descending
// order flips the key and keeps equal values in their original order, as the CPU does.
constexpr const char* kSortSrc = R"metal(
#include <metal_stdlib>
using namespace metal;

struct SortParams { uint length; uint width; uint descending; uint n; uint tile; };

inline bool before(ulong ka, uint ia, ulong kb, uint ib) { return ka < kb || (ka == kb && ia < ib); }
inline ulong key_of_float(float f) {
  if (isnan(f)) return 0xFFFFFFFFul;
  if (f == 0.0f) f = 0.0f;  // -0.0 and 0.0 are equal, so they keep their original order
  const uint u = as_type<uint>(f);
  return ulong((u & 0x80000000u) ? ~u : (u | 0x80000000u));
}

#define KEYS(NAME, T, TOP, EXPR)                                                                              \
  kernel void NAME(const device T* in [[buffer(0)]], device ulong* key [[buffer(1)]],                         \
                   device uint* idx [[buffer(2)]], constant SortParams& p [[buffer(3)]],                      \
                   uint gid [[thread_position_in_grid]]) {                                                     \
    const T v = in[gid];                                                                                       \
    ulong k = (EXPR);                                                                                          \
    if (p.descending != 0u) k = TOP - k;                                                                       \
    key[gid] = k;                                                                                              \
    idx[gid] = gid % p.length;                                                                                 \
  }
#define TOP32 0xFFFFFFFFul
#define TOP64 0xFFFFFFFFFFFFFFFFul
KEYS(keys_f32, float, TOP32, key_of_float(v))
KEYS(keys_f16, half, TOP32, key_of_float(float(v)))
KEYS(keys_bf16, ushort, TOP32, key_of_float(as_type<float>(uint(v) << 16)))
KEYS(keys_i32, int, TOP32, ulong(as_type<uint>(v) ^ 0x80000000u))
KEYS(keys_i16, short, TOP32, ulong(as_type<uint>(int(v)) ^ 0x80000000u))
KEYS(keys_i8, char, TOP32, ulong(as_type<uint>(int(v)) ^ 0x80000000u))
KEYS(keys_u8, uchar, TOP32, ulong(v))
KEYS(keys_u16, ushort, TOP32, ulong(v))
KEYS(keys_u32, uint, TOP32, ulong(v))
KEYS(keys_i64, long, TOP64, as_type<ulong>(v) ^ 0x8000000000000000ul)
KEYS(keys_u64, ulong, TOP64, v)

#define TILE(T)                                                                                               \
  kernel void tile_##T(device ulong* key [[buffer(0)]], device uint* idx [[buffer(1)]],                       \
                       constant SortParams& p [[buffer(2)]], uint tg [[threadgroup_position_in_grid]],        \
                       uint t [[thread_position_in_threadgroup]]) {                                            \
    threadgroup ulong sk[T];                                                                                   \
    threadgroup uint si[T];                                                                                    \
    const uint tiles = (p.length + T - 1) / T;                                                                 \
    const uint lane = tg / tiles;                                                                              \
    const uint first = (tg % tiles) * T;                                                                       \
    const uint remaining = min(uint(T), p.length - first);                                                     \
    const uint base = lane * p.length + first;                                                                 \
    for (uint j = t; j < T; j += T / 2) {                                                                      \
      if (j < remaining) { sk[j] = key[base + j]; si[j] = idx[base + j]; }                                     \
      else { sk[j] = 0xFFFFFFFFFFFFFFFFul; si[j] = 0xFFFFFFFFu; }                                              \
    }                                                                                                          \
    threadgroup_barrier(mem_flags::mem_threadgroup);                                                           \
    for (uint k = 2; k <= T; k <<= 1) {                                                                        \
      for (uint j = k >> 1; j > 0; j >>= 1) {                                                                  \
        for (uint i = t; i < T; i += T / 2) {                                                                  \
          const uint o = i ^ j;                                                                                \
          if (o > i) {                                                                                         \
            const bool up = (i & k) == 0;                                                                      \
            const bool swap = up ? before(sk[o], si[o], sk[i], si[i]) : before(sk[i], si[i], sk[o], si[o]);    \
            if (swap) {                                                                                        \
              const ulong tk = sk[i]; sk[i] = sk[o]; sk[o] = tk;                                               \
              const uint ti = si[i]; si[i] = si[o]; si[o] = ti;                                                \
            }                                                                                                  \
          }                                                                                                    \
        }                                                                                                      \
        threadgroup_barrier(mem_flags::mem_threadgroup);                                                       \
      }                                                                                                        \
    }                                                                                                          \
    for (uint j = t; j < remaining; j += T / 2) { key[base + j] = sk[j]; idx[base + j] = si[j]; }              \
  }
TILE(32)
TILE(128)
TILE(1024)

// Runs of `width` are sorted; this merges each pair of neighbours. An element lands at its place in its own run plus
// the number of elements in the other run that come before it.
kernel void merge_pass(const device ulong* kin [[buffer(0)]], const device uint* iin [[buffer(1)]],
                       device ulong* kout [[buffer(2)]], device uint* iout [[buffer(3)]],
                       constant SortParams& p [[buffer(4)]], uint gid [[thread_position_in_grid]]) {
  if (gid >= p.n) return;
  const uint lane = gid / p.length;
  const uint pos = gid % p.length;
  const uint base = lane * p.length;
  const uint w = p.width;
  const uint start = (pos / (2u * w)) * 2u * w;
  const uint within = pos - start;
  const bool mine = within >= w;
  const uint i = mine ? within - w : within;
  const uint ostart = mine ? start : start + w;
  const uint oend = mine ? start + w : min(start + 2u * w, p.length);
  const ulong key = kin[base + pos];
  const uint at = iin[base + pos];
  uint lo = 0;
  uint hi = ostart < oend ? oend - ostart : 0u;
  while (lo < hi) {
    const uint mid = (lo + hi) / 2u;
    if (before(kin[base + ostart + mid], iin[base + ostart + mid], key, at)) lo = mid + 1u; else hi = mid;
  }
  const uint dst = base + start + i + lo;
  kout[dst] = key;
  iout[dst] = at;
}

// Selection of a few: each thread keeps the best `p.width` (at most 16) of a chunk of 256 consecutive elements of a lane
// in registers, so the sort that follows sees a few candidates per chunk instead of every element.
kernel void prune_small(const device ulong* kin [[buffer(0)]], const device uint* iin [[buffer(1)]],
                        device ulong* kout [[buffer(2)]], device uint* iout [[buffer(3)]],
                        constant SortParams& p [[buffer(4)]], uint gid [[thread_position_in_grid]]) {
  const uint chunk_len = 256u;
  const uint chunks = (p.length + chunk_len - 1) / chunk_len;
  const uint lane = gid / chunks;
  const uint chunk = gid % chunks;
  const uint base = lane * p.length + chunk * chunk_len;
  const uint len = min(chunk_len, p.length - chunk * chunk_len);
  const uint keep = p.width;
  ulong bk[16];
  uint bi[16];
  uint held = 0;
  for (uint e = 0; e < len; ++e) {
    const ulong k = kin[base + e];
    const uint i = iin[base + e];
    if (held == keep && !before(k, i, bk[keep - 1], bi[keep - 1])) continue;
    uint pos = held < keep ? held++ : keep - 1;
    while (pos > 0 && before(k, i, bk[pos - 1], bi[pos - 1])) {
      bk[pos] = bk[pos - 1];
      bi[pos] = bi[pos - 1];
      --pos;
    }
    bk[pos] = k;
    bi[pos] = i;
  }
  for (uint j = 0; j < keep; ++j) {
    kout[gid * keep + j] = j < held ? bk[j] : 0xFFFFFFFFFFFFFFFFul;
    iout[gid * keep + j] = j < held ? bi[j] : 0xFFFFFFFFu;
  }
}

// Selection: each sorted tile of a lane hands on its first `width` elements (the lane's best candidates), packed.
kernel void keep_best(const device ulong* kin [[buffer(0)]], const device uint* iin [[buffer(1)]],
                      device ulong* kout [[buffer(2)]], device uint* iout [[buffer(3)]],
                      constant SortParams& p [[buffer(4)]], uint gid [[thread_position_in_grid]]) {
  // p.length: length of a lane now, p.width: how many to keep per tile, p.tile: tile size, p.n: elements written
  const uint tiles = (p.length + p.tile - 1) / p.tile;
  const uint last = p.length - (tiles - 1) * p.tile;
  const uint out_len = (tiles - 1) * p.width + min(p.width, last);
  const uint lane = gid / out_len;
  const uint q = gid % out_len;
  const uint tile = q / p.width;
  const uint j = q % p.width;
  const uint src = lane * p.length + tile * p.tile + j;
  kout[gid] = kin[src];
  iout[gid] = iin[src];
}

// The first `width` places of every lane of `idx` (lanes are p.n apart) gather their values from the original lanes.
#define EMIT_FIRST(NAME, T)                                                                                    \
  kernel void NAME(const device T* in [[buffer(0)]], const device uint* idx [[buffer(1)]],                    \
                   device T* outv [[buffer(2)]], device long* outi [[buffer(3)]],                              \
                   constant SortParams& p [[buffer(4)]], uint gid [[thread_position_in_grid]]) {              \
    const uint lane = gid / p.width;                                                                           \
    const uint at = idx[lane * p.n + gid % p.width];                                                           \
    outv[gid] = in[lane * p.length + at];                                                                      \
    outi[gid] = long(at);                                                                                      \
  }
EMIT_FIRST(first_1, uchar)
EMIT_FIRST(first_2, ushort)
EMIT_FIRST(first_4, uint)
EMIT_FIRST(first_8, ulong)

#define EMIT(NAME, T)                                                                                          \
  kernel void NAME(const device T* in [[buffer(0)]], const device uint* idx [[buffer(1)]],                    \
                   device T* outv [[buffer(2)]], device long* outi [[buffer(3)]],                              \
                   constant SortParams& p [[buffer(4)]], uint gid [[thread_position_in_grid]]) {              \
    const uint at = idx[gid];                                                                                  \
    outv[gid] = in[(gid / p.length) * p.length + at];                                                          \
    outi[gid] = long(at);                                                                                      \
  }
EMIT(emit_1, uchar)
EMIT(emit_2, ushort)
EMIT(emit_4, uint)
EMIT(emit_8, ulong)
)metal";

struct SortParams {
  std::uint32_t length;
  std::uint32_t width;
  std::uint32_t descending;
  std::uint32_t n;
  std::uint32_t tile = 0;
};

constexpr std::int64_t kMostPositions = 0xffffffffLL;  // the kernels count in 32 bits

const char* key_kernel_(ScalarType st) noexcept {
  switch (st) {
    case ScalarType::Float32: return "keys_f32";
    case ScalarType::Float16: return "keys_f16";
    case ScalarType::BFloat16: return "keys_bf16";
    case ScalarType::Int32: return "keys_i32";
    case ScalarType::Int16: return "keys_i16";
    case ScalarType::Int8: return "keys_i8";
    case ScalarType::Bool:
    case ScalarType::UInt8: return "keys_u8";
    case ScalarType::UInt16: return "keys_u16";
    case ScalarType::UInt32: return "keys_u32";
    case ScalarType::Int64: return "keys_i64";
    case ScalarType::UInt64: return "keys_u64";
    default: return nullptr;
  }
}

id<MTLComputePipelineState> sort_pipeline_(const char* name) {
  static std::mutex guard;
  static id<MTLLibrary> library = nil;
  static NSMutableDictionary<NSString*, id<MTLComputePipelineState>>* made = nil;
  const std::lock_guard<std::mutex> lock(guard);
  NSError* error = nil;
  if (library == nil) {
    library = [shared_device_mm() newLibraryWithSource:[NSString stringWithUTF8String:kSortSrc] options:nil error:&error];
    if (library == nil) throw_error("mps::sorting: could not compile the sort kernels");
    made = [NSMutableDictionary new];
  }
  NSString* key = [NSString stringWithUTF8String:name];
  if (made[key] == nil) {
    id<MTLFunction> fn = [library newFunctionWithName:key];
    if (fn == nil) throw_error(std::string("mps::sorting: could not build ") + name);
    made[key] = [shared_device_mm() newComputePipelineStateWithFunction:fn error:&error];
    if (made[key] == nil) throw_error(std::string("mps::sorting: could not build ") + name);
  }
  return made[key];
}

bool supported_dtype_(ScalarType st) noexcept { return key_kernel_(st) != nullptr; }

// `lanes` is contiguous, shaped [..., length]; every lane is sorted on its own.
// With keep > 0 only the first `keep` places of every lane are wanted: sorted tiles hand on their best `keep` and the
// rest is dropped, so the long merge passes never run. Needs keep <= 256 so each round shrinks the lane.
constexpr std::int64_t kMostKept = 256;

std::pair<Series, Series> sort_lanes_(const Series& lanes, std::int64_t length, bool descending, std::int64_t keep = 0) {
  const std::int64_t n = lanes.numel();
  if (n > kMostPositions || length > kMostPositions) throw_error("mps::sorting: more than 2^32 elements");
  const std::int64_t count = n / length;
  const std::size_t item = static_cast<std::size_t>(lanes.itemsize());
  const char* emit_name = item == 1 ? "emit_1" : item == 2 ? "emit_2" : item == 4 ? "emit_4" : "emit_8";

  const bool select = keep > 0 && keep <= kMostKept && keep < length;
  std::vector<std::int64_t> out_sizes(lanes.sizes().begin(), lanes.sizes().end());
  if (select) out_sizes.back() = keep;
  Series values = pluss::codem::factory::empty(out_sizes, lanes.scalar_type(), Platform::MPS);
  Series indices = pluss::codem::factory::empty(out_sizes, ScalarType::Int64, Platform::MPS);
  Series keys[2] = {pluss::codem::factory::empty({n}, ScalarType::Int64, Platform::MPS),
                    pluss::codem::factory::empty({n}, ScalarType::Int64, Platform::MPS)};
  Series places[2] = {pluss::codem::factory::empty({n}, ScalarType::Int32, Platform::MPS),
                      pluss::codem::factory::empty({n}, ScalarType::Int32, Platform::MPS)};

  @autoreleasepool {
    const std::size_t total = static_cast<std::size_t>(n);
    const std::size_t wanted = static_cast<std::size_t>(values.numel());
    const Bound in_buf = bind_read_mm(lanes, total * item);
    const Bound values_buf = bind_write_mm(values, wanted * item);
    const Bound indices_buf = bind_write_mm(indices, wanted * sizeof(std::int64_t));
    const Bound key_buf[2] = {bind_write_mm(keys[0], total * 8), bind_write_mm(keys[1], total * 8)};
    const Bound place_buf[2] = {bind_write_mm(places[0], total * 4), bind_write_mm(places[1], total * 4)};
    id<MTLCommandBuffer> cb = create_command_buffer_mm(shared_queue_mm());
    id<MTLComputeCommandEncoder> enc = create_compute_encoder_mm(cb);
    if (in_buf.buffer == nil || values_buf.buffer == nil || indices_buf.buffer == nil || key_buf[0].buffer == nil ||
        key_buf[1].buffer == nil || place_buf[0].buffer == nil || place_buf[1].buffer == nil || enc == nil) {
      throw_error("mps::sorting: failed to set up the sort");
    }
    // One encoder, and its dispatches run one after the other, so each step sees what the one before wrote.
    const auto per_element = [&](id<MTLComputePipelineState> pso) {
      const NSUInteger group = std::min<NSUInteger>(256, pso.maxTotalThreadsPerThreadgroup);
      [enc dispatchThreads:MTLSizeMake(static_cast<NSUInteger>(n), 1, 1) threadsPerThreadgroup:MTLSizeMake(group, 1, 1)];
    };

    SortParams params{static_cast<std::uint32_t>(length), 1u, descending ? 1u : 0u, static_cast<std::uint32_t>(n)};

    id<MTLComputePipelineState> keys_pso = sort_pipeline_(key_kernel_(lanes.scalar_type()));
    [enc setComputePipelineState:keys_pso];
    set_buffer(enc, in_buf, 0);
    set_buffer(enc, key_buf[0], 1);
    set_buffer(enc, place_buf[0], 2);
    [enc setBytes:&params length:sizeof(params) atIndex:3];
    per_element(keys_pso);

    const auto tile_for = [](std::int64_t len) { return len <= 32 ? 32u : len <= 128 ? 128u : 1024u; };
    const auto sort_tiles = [&](std::uint32_t tile, std::int64_t len, int buf) {
      id<MTLComputePipelineState> tile_pso =
          sort_pipeline_(tile == 32 ? "tile_32" : tile == 128 ? "tile_128" : "tile_1024");
      [enc setComputePipelineState:tile_pso];
      set_buffer(enc, key_buf[buf], 0);
      set_buffer(enc, place_buf[buf], 1);
      [enc setBytes:&params length:sizeof(params) atIndex:2];
      [enc dispatchThreadgroups:MTLSizeMake(static_cast<NSUInteger>(count * ((len + tile - 1) / tile)), 1, 1)
          threadsPerThreadgroup:MTLSizeMake(tile / 2, 1, 1)];
    };

    int now = 0;
    std::int64_t cur = length;  // length of a lane in key_buf[now]
    if (select) {
      id<MTLComputePipelineState> keep_pso = sort_pipeline_("keep_best");
      if (keep <= 16 && cur >= 4096) {
        const std::int64_t chunks = (cur + 255) / 256;
        id<MTLComputePipelineState> prune_pso = sort_pipeline_("prune_small");
        params.length = static_cast<std::uint32_t>(cur);
        params.width = static_cast<std::uint32_t>(keep);
        [enc setComputePipelineState:prune_pso];
        set_buffer(enc, key_buf[0], 0);
        set_buffer(enc, place_buf[0], 1);
        set_buffer(enc, key_buf[1], 2);
        set_buffer(enc, place_buf[1], 3);
        [enc setBytes:&params length:sizeof(params) atIndex:4];
        [enc dispatchThreads:MTLSizeMake(static_cast<NSUInteger>(count * chunks), 1, 1)
            threadsPerThreadgroup:MTLSizeMake(64, 1, 1)];
        cur = chunks * keep;
        now = 1;
      }
      for (;;) {
        const std::uint32_t tile = tile_for(cur);
        params.length = static_cast<std::uint32_t>(cur);
        sort_tiles(tile, cur, now);
        const std::int64_t tiles = (cur + tile - 1) / tile;
        if (tiles == 1) break;
        const std::int64_t next = (tiles - 1) * keep + std::min<std::int64_t>(keep, cur - (tiles - 1) * tile);
        params.width = static_cast<std::uint32_t>(keep);
        params.tile = tile;
        [enc setComputePipelineState:keep_pso];
        set_buffer(enc, key_buf[now], 0);
        set_buffer(enc, place_buf[now], 1);
        set_buffer(enc, key_buf[now ^ 1], 2);
        set_buffer(enc, place_buf[now ^ 1], 3);
        [enc setBytes:&params length:sizeof(params) atIndex:4];
        [enc dispatchThreads:MTLSizeMake(static_cast<NSUInteger>(count * next), 1, 1)
            threadsPerThreadgroup:MTLSizeMake(256, 1, 1)];
        cur = next;
        now ^= 1;
      }
      params.length = static_cast<std::uint32_t>(length);
      params.width = static_cast<std::uint32_t>(keep);
      params.n = static_cast<std::uint32_t>(cur);
      id<MTLComputePipelineState> first_pso =
          sort_pipeline_(item == 1 ? "first_1" : item == 2 ? "first_2" : item == 4 ? "first_4" : "first_8");
      [enc setComputePipelineState:first_pso];
      set_buffer(enc, in_buf, 0);
      set_buffer(enc, place_buf[now], 1);
      set_buffer(enc, values_buf, 2);
      set_buffer(enc, indices_buf, 3);
      [enc setBytes:&params length:sizeof(params) atIndex:4];
      [enc dispatchThreads:MTLSizeMake(wanted, 1, 1) threadsPerThreadgroup:MTLSizeMake(256, 1, 1)];
    } else {
      const std::uint32_t tile = tile_for(length);
      sort_tiles(tile, length, 0);
      id<MTLComputePipelineState> merge_pso = sort_pipeline_("merge_pass");
      for (std::uint64_t width = tile; width < static_cast<std::uint64_t>(length); width *= 2, now ^= 1) {
        params.width = static_cast<std::uint32_t>(width);
        [enc setComputePipelineState:merge_pso];
        set_buffer(enc, key_buf[now], 0);
        set_buffer(enc, place_buf[now], 1);
        set_buffer(enc, key_buf[now ^ 1], 2);
        set_buffer(enc, place_buf[now ^ 1], 3);
        [enc setBytes:&params length:sizeof(params) atIndex:4];
        per_element(merge_pso);
      }
      id<MTLComputePipelineState> emit_pso = sort_pipeline_(emit_name);
      [enc setComputePipelineState:emit_pso];
      set_buffer(enc, in_buf, 0);
      set_buffer(enc, place_buf[now], 1);
      set_buffer(enc, values_buf, 2);
      set_buffer(enc, indices_buf, 3);
      [enc setBytes:&params length:sizeof(params) atIndex:4];
      per_element(emit_pso);
    }

    [enc endEncoding];
    submit_command_buffer_mm(cb, n);
    device_wrote_mm(values, cb);
    device_wrote_mm(indices, cb);
    device_wrote_mm(keys[0], cb);
    device_wrote_mm(keys[1], cb);
    device_wrote_mm(places[0], cb);
    device_wrote_mm(places[1], cb);
  }
  return {values, indices};
}

std::pair<Series, Series> sorted_(const Series& a, std::int64_t dim, bool descending, std::int64_t keep = 0) {
  if (!runtime_available()) throw_error("mps::sorting: the Metal runtime is unavailable");
  if (a.platform() != Platform::MPS) throw_error("mps::sorting: expected MPS input");
  if (a.dim() <= 0) throw_error("mps::sorting: expected rank >= 1 input");
  if (!supported_dtype_(a.scalar_type())) throw_error("mps::sorting: unsupported dtype");
  const auto nd = a.dim();
  if (dim < 0) dim += nd;
  if (dim < 0 || dim >= nd) throw_error("mps::sorting: dim out of range");
  series_tape::DisableGrad no_grad;
  const std::int64_t length = a.sizes()[static_cast<std::size_t>(dim)];
  if (a.numel() == 0) {
    return {a.clone(), pluss::codem::factory::zeros(a.sizes(), ScalarType::Int64).to(Platform::MPS)};
  }
  const Series lanes = dim == nd - 1 ? a.contiguous() : a.transpose(dim, nd - 1).contiguous();
  auto [values, indices] = sort_lanes_(lanes, length, descending, keep);
  if (dim != nd - 1) {
    values = values.transpose(dim, nd - 1).contiguous();
    indices = indices.transpose(dim, nd - 1).contiguous();
  }
  return {values, indices};
}

} // namespace

bool supports_sort_selection(const Series& a, std::int64_t dim, bool stable) noexcept {
  (void)stable;  // every full sort keeps equal values in their original order
  if (!runtime_available()) {
    return false;
  }
  if (!a.defined() || a.platform() != Platform::MPS || a.dim() <= 0 || a.numel() == 0) {
    return false;
  }
  if (!supported_dtype_(a.scalar_type())) {
    return false;
  }
  const auto nd = a.dim();
  return dim >= -nd && dim < nd;
}

std::pair<Series, Series> sort_with_indices(const Series& a, std::int64_t dim, bool descending) {
  return sorted_(a, dim, descending);
}

std::pair<Series, Series> topk_with_indices(const Series& a, std::int64_t k, std::int64_t dim, bool largest) {
  if (dim < 0) dim += a.dim();
  if (dim < 0 || dim >= a.dim()) throw_error("mps::sorting: dim out of range");
  if (k < 0 || k > a.sizes()[static_cast<std::size_t>(dim)]) throw_error("mps::sorting: k out of range");
  if (k == 0) {
    std::vector<std::int64_t> sizes(a.sizes().begin(), a.sizes().end());
    sizes[static_cast<std::size_t>(dim)] = 0;
    return {pluss::codem::factory::empty(sizes, a.scalar_type(), Platform::MPS),
            pluss::codem::factory::empty(sizes, ScalarType::Int64, Platform::MPS)};
  }
  auto [values, indices] = sorted_(a, dim, largest, k);
  if (values.sizes()[static_cast<std::size_t>(dim)] == k) return {values, indices};
  return {values.slice(dim, 0, k).contiguous(), indices.slice(dim, 0, k).contiguous()};
}

Series argsort(const Series& a, std::int64_t dim, bool descending) {
  return sorted_(a, dim, descending).second;
}

Series kthvalue(const Series& a, std::int64_t k, std::int64_t dim, bool keepdim) {
  if (a.platform() != Platform::MPS) throw_error("mps::sorting::kthvalue: expected MPS input");
  if (a.dim() <= 0) throw_error("mps::sorting::kthvalue: expected rank >= 1 input");
  const auto nd = a.dim();
  if (dim < 0) dim += nd;
  if (dim < 0 || dim >= nd) throw_error("mps::sorting::kthvalue: dim out of range");
  if (k < 1 || k > a.sizes()[static_cast<std::size_t>(dim)]) throw_error("mps::sorting::kthvalue: k out of range");
  Series out = topk_with_indices(a, k, dim, /*largest=*/false).first.select(dim, k - 1);
  if (keepdim) out = out.unsqueeze(dim);
  return out.contiguous();
}

} // namespace pluss::codem::native::mps
