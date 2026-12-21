#include "CodeM/native/mps/Decomp.h"

#include "CodeM/core/Errors.h"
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

namespace pluss::codem::native::mps {
namespace {

// One threadgroup per matrix. Jacobi methods rotate disjoint column pairs together (round-robin pairing), one pair per
// SIMD group, so a round needs no locking and the rounds are separated by a barrier.
constexpr const char* kDecompSrc = R"metal(
#include <metal_stdlib>
using namespace metal;

struct QrParams { uint m; uint n; uint qc; uint rr; };

// Householder QR, LAPACK sign convention (dlarfg): the reflector's beta takes the sign opposite to the pivot, and a
// column with nothing below its diagonal is left alone.
kernel void qr_house(device float* R [[buffer(0)]], device float* Q [[buffer(1)]], device float* tau [[buffer(2)]],
                     device float* Rout [[buffer(3)]], constant QrParams& p [[buffer(4)]],
                     uint t [[thread_index_in_threadgroup]], uint T [[threads_per_threadgroup]]) {
  threadgroup float part[1024];
  threadgroup float shared[4];
  const uint m = p.m, n = p.n, qc = p.qc, rr = p.rr;
  const uint K = min(m, n);
  for (uint k = 0; k < K; ++k) {
    float s = 0.0f;
    for (uint i = k + 1 + t; i < m; i += T) { const float v = R[i * n + k]; s += v * v; }
    part[t] = s;
    threadgroup_barrier(mem_flags::mem_threadgroup);
    for (uint w = T / 2; w > 0; w >>= 1) {
      if (t < w) part[t] += part[t + w];
      threadgroup_barrier(mem_flags::mem_threadgroup);
    }
    if (t == 0) {
      const float alpha = R[k * n + k];
      const float xn2 = part[0];
      if (xn2 == 0.0f) {
        shared[0] = 0.0f; shared[1] = 0.0f; shared[2] = alpha;  // tau, scale, beta
      } else {
        const float beta = -copysign(sqrt(alpha * alpha + xn2), alpha);
        shared[0] = (beta - alpha) / beta;
        shared[1] = 1.0f / (alpha - beta);
        shared[2] = beta;
      }
      tau[k] = shared[0];
    }
    threadgroup_barrier(mem_flags::mem_device | mem_flags::mem_threadgroup);
    const float tk = shared[0], scale = shared[1], beta = shared[2];
    if (tk != 0.0f) {
      for (uint i = k + 1 + t; i < m; i += T) R[i * n + k] *= scale;
    }
    if (t == 0) R[k * n + k] = beta;
    threadgroup_barrier(mem_flags::mem_device | mem_flags::mem_threadgroup);
    if (tk != 0.0f) {
      for (uint j = k + 1 + t; j < n; j += T) {
        float w = R[k * n + j];
        for (uint i = k + 1; i < m; ++i) w += R[i * n + k] * R[i * n + j];
        w *= tk;
        R[k * n + j] -= w;
        for (uint i = k + 1; i < m; ++i) R[i * n + j] -= R[i * n + k] * w;
      }
    }
    threadgroup_barrier(mem_flags::mem_device | mem_flags::mem_threadgroup);
  }
  for (uint e = t; e < m * qc; e += T) Q[e] = (e / qc == e % qc) ? 1.0f : 0.0f;
  threadgroup_barrier(mem_flags::mem_device | mem_flags::mem_threadgroup);
  for (uint kk = K; kk > 0; --kk) {
    const uint k = kk - 1;
    const float tk = tau[k];
    if (tk != 0.0f) {
      for (uint j = k + t; j < qc; j += T) {
        float w = Q[k * qc + j];
        for (uint i = k + 1; i < m; ++i) w += R[i * n + k] * Q[i * qc + j];
        w *= tk;
        Q[k * qc + j] -= w;
        for (uint i = k + 1; i < m; ++i) Q[i * qc + j] -= R[i * n + k] * w;
      }
    }
    threadgroup_barrier(mem_flags::mem_device | mem_flags::mem_threadgroup);
  }
  for (uint e = t; e < rr * n; e += T) {
    const uint i = e / n, j = e % n;
    Rout[e] = i <= j ? R[e] : 0.0f;
  }
}

struct JParams { uint m; uint n; uint N; uint sweeps; float tol; };

// The pair (a, b) of slot `slot` in round `r` of the round-robin schedule over N (even) players.
inline void round_pair(uint N, uint r, uint slot, thread uint& a, thread uint& b) {
  const uint M = N - 1;
  if (slot == 0) { a = N - 1; b = r % M; return; }
  a = (slot + r) % M;
  b = (N - 1 - slot + r) % M;
}

kernel void jacobi_svd(device float* Ut [[buffer(0)]], device float* Vt [[buffer(1)]], device float* S [[buffer(2)]],
                       constant JParams& p, uint tid [[thread_index_in_threadgroup]],
                       uint sg [[simdgroup_index_in_threadgroup]], uint lane [[thread_index_in_simdgroup]],
                       uint nsg [[simdgroups_per_threadgroup]], uint T [[threads_per_threadgroup]]) {
  threadgroup float maxrel[32];
  const uint m = p.m, n = p.n, N = p.N;
  for (uint e = tid; e < n * n; e += T) Vt[e] = (e / n == e % n) ? 1.0f : 0.0f;
  threadgroup_barrier(mem_flags::mem_device | mem_flags::mem_threadgroup);
  for (uint sweep = 0; sweep < p.sweeps; ++sweep) {
    float local_max = 0.0f;
    for (uint r = 0; r + 1 < N; ++r) {
      for (uint slot = sg; slot < N / 2; slot += nsg) {
        uint a, b;
        round_pair(N, r, slot, a, b);
        if (a >= n || b >= n) continue;
        float al = 0.0f, be = 0.0f, ga = 0.0f;
        for (uint i = lane; i < m; i += 32) {
          const float x = Ut[a * m + i], y = Ut[b * m + i];
          al += x * x; be += y * y; ga += x * y;
        }
        al = simd_sum(al); be = simd_sum(be); ga = simd_sum(ga);
        const float denom = sqrt(al * be);
        const float rel = denom > 0.0f ? fabs(ga) / denom : 0.0f;
        local_max = max(local_max, rel);
        if (rel > p.tol) {
          const float zeta = (be - al) / (2.0f * ga);
          const float tt = copysign(1.0f, zeta) / (fabs(zeta) + sqrt(1.0f + zeta * zeta));
          const float c = 1.0f / sqrt(1.0f + tt * tt);
          const float s = c * tt;
          for (uint i = lane; i < m; i += 32) {
            const float x = Ut[a * m + i], y = Ut[b * m + i];
            Ut[a * m + i] = c * x - s * y;
            Ut[b * m + i] = s * x + c * y;
          }
          for (uint i = lane; i < n; i += 32) {
            const float x = Vt[a * n + i], y = Vt[b * n + i];
            Vt[a * n + i] = c * x - s * y;
            Vt[b * n + i] = s * x + c * y;
          }
        }
      }
      threadgroup_barrier(mem_flags::mem_device | mem_flags::mem_threadgroup);
    }
    maxrel[sg] = simd_max(local_max);
    threadgroup_barrier(mem_flags::mem_threadgroup);
    float worst = 0.0f;
    for (uint g = 0; g < nsg; ++g) worst = max(worst, maxrel[g]);
    threadgroup_barrier(mem_flags::mem_threadgroup);
    if (worst <= p.tol) break;
  }
  for (uint j = sg; j < n; j += nsg) {
    float q = 0.0f;
    for (uint i = lane; i < m; i += 32) { const float x = Ut[j * m + i]; q += x * x; }
    q = sqrt(simd_sum(q));
    if (lane == 0) S[j] = q;
    if (q > 0.0f) for (uint i = lane; i < m; i += 32) Ut[j * m + i] /= q;
  }
}

kernel void jacobi_eigh(device float* A [[buffer(0)]], device float* Vt [[buffer(1)]], device float* W [[buffer(2)]],
                        constant JParams& p, uint tid [[thread_index_in_threadgroup]],
                        uint sg [[simdgroup_index_in_threadgroup]], uint lane [[thread_index_in_simdgroup]],
                        uint nsg [[simdgroups_per_threadgroup]], uint T [[threads_per_threadgroup]]) {
  threadgroup float cc[512];
  threadgroup float ss[512];
  threadgroup float maxoff[32];
  threadgroup float fro2[32];
  const uint n = p.n, N = p.N;
  for (uint e = tid; e < n * n; e += T) Vt[e] = (e / n == e % n) ? 1.0f : 0.0f;
  float f = 0.0f;
  for (uint e = tid; e < n * n; e += T) f += A[e] * A[e];
  f = simd_sum(f);
  if (lane == 0) fro2[sg] = f;
  threadgroup_barrier(mem_flags::mem_device | mem_flags::mem_threadgroup);
  float total = 0.0f;
  for (uint g = 0; g < nsg; ++g) total += fro2[g];
  const float threshold = p.tol * sqrt(total);
  for (uint sweep = 0; sweep < p.sweeps; ++sweep) {
    float local_max = 0.0f;
    for (uint r = 0; r + 1 < N; ++r) {
      for (uint slot = sg; slot < N / 2; slot += nsg) {
        uint a, b;
        round_pair(N, r, slot, a, b);
        float c = 1.0f, s = 0.0f;
        if (a < n && b < n && lane == 0) {
          const float app = A[a * n + a], aqq = A[b * n + b], apq = A[a * n + b];
          local_max = max(local_max, fabs(apq));
          if (fabs(apq) > threshold * 1e-3f && fabs(apq) > 1e-30f) {
            const float theta = (aqq - app) / (2.0f * apq);
            const float tt = copysign(1.0f, theta) / (fabs(theta) + sqrt(theta * theta + 1.0f));
            c = 1.0f / sqrt(1.0f + tt * tt);
            s = c * tt;
          }
        }
        if (lane == 0) { cc[slot] = c; ss[slot] = s; }
      }
      threadgroup_barrier(mem_flags::mem_device | mem_flags::mem_threadgroup);
      // A <- A J (columns), V <- V J
      for (uint e = tid; e < (N / 2) * n; e += T) {
        const uint slot = e / n, i = e % n;
        uint a, b;
        round_pair(N, r, slot, a, b);
        if (a >= n || b >= n) continue;
        const float c = cc[slot], s = ss[slot];
        if (s == 0.0f) continue;
        const float x = A[i * n + a], y = A[i * n + b];
        A[i * n + a] = c * x - s * y;
        A[i * n + b] = s * x + c * y;
        const float vx = Vt[a * n + i], vy = Vt[b * n + i];
        Vt[a * n + i] = c * vx - s * vy;
        Vt[b * n + i] = s * vx + c * vy;
      }
      threadgroup_barrier(mem_flags::mem_device | mem_flags::mem_threadgroup);
      // A <- J^T A (rows)
      for (uint e = tid; e < (N / 2) * n; e += T) {
        const uint slot = e / n, i = e % n;
        uint a, b;
        round_pair(N, r, slot, a, b);
        if (a >= n || b >= n) continue;
        const float c = cc[slot], s = ss[slot];
        if (s == 0.0f) continue;
        const float x = A[a * n + i], y = A[b * n + i];
        A[a * n + i] = c * x - s * y;
        A[b * n + i] = s * x + c * y;
      }
      threadgroup_barrier(mem_flags::mem_device | mem_flags::mem_threadgroup);
    }
    maxoff[sg] = simd_max(local_max);
    threadgroup_barrier(mem_flags::mem_threadgroup);
    float worst = 0.0f;
    for (uint g = 0; g < nsg; ++g) worst = max(worst, maxoff[g]);
    threadgroup_barrier(mem_flags::mem_threadgroup);
    if (worst <= threshold * 1e-3f) break;
  }
  for (uint i = tid; i < n; i += T) W[i] = A[i * n + i];
}
)metal";

struct QrParams { std::uint32_t m, n, qc, rr; };
struct JParams { std::uint32_t m, n, N, sweeps; float tol; };

constexpr std::int64_t kMostSide = 1024;

id<MTLComputePipelineState> decomp_pipeline_(const char* name) {
  static std::mutex guard;
  static id<MTLLibrary> library = nil;
  static NSMutableDictionary<NSString*, id<MTLComputePipelineState>>* made = nil;
  const std::lock_guard<std::mutex> lock(guard);
  NSError* error = nil;
  if (library == nil) {
    library = [shared_device_mm() newLibraryWithSource:[NSString stringWithUTF8String:kDecompSrc] options:nil error:&error];
    if (library == nil) {
      throw_error(std::string("mps::decomposition: could not compile the kernels: ") +
                  (error != nil ? [[error localizedDescription] UTF8String] : ""));
    }
    made = [NSMutableDictionary new];
  }
  NSString* key = [NSString stringWithUTF8String:name];
  if (made[key] == nil) {
    id<MTLFunction> fn = [library newFunctionWithName:key];
    if (fn == nil) throw_error("mps::decomposition: could not build the kernel");
    made[key] = [shared_device_mm() newComputePipelineStateWithFunction:fn error:&error];
    if (made[key] == nil) throw_error("mps::decomposition: could not build the kernel");
  }
  return made[key];
}

bool float_matrix_(const Series& a) noexcept {
  return runtime_available() && a.defined() && a.platform() == Platform::MPS && a.scalar_type() == ScalarType::Float32 &&
         a.dim() == 2 && a.numel() > 0 && a.sizes()[0] <= kMostSide && a.sizes()[1] <= kMostSide;
}

Series fresh_(std::initializer_list<std::int64_t> sizes) {
  return pluss::codem::factory::empty(std::vector<std::int64_t>(sizes), ScalarType::Float32, Platform::MPS);
}

std::size_t bytes_(const Series& s) { return static_cast<std::size_t>(s.numel()) * 4; }

// Runs `kernel` with one threadgroup of `threads` over the buffers; `params` is the constant buffer.
template <class Params>
void run_one_group_(const char* kernel, std::initializer_list<const Series*> buffers, const Params& params,
                    std::uint32_t threads) {
  @autoreleasepool {
    id<MTLComputePipelineState> pso = decomp_pipeline_(kernel);
    id<MTLCommandBuffer> cb = create_command_buffer_mm(shared_queue_mm());
    id<MTLComputeCommandEncoder> enc = create_compute_encoder_mm(cb);
    if (enc == nil) throw_error("mps::decomposition: failed to set up the pass");
    [enc setComputePipelineState:pso];
    NSUInteger slot = 0;
    for (const Series* s : buffers) {
      const Bound b = bind_write_mm(*s, bytes_(*s));
      if (b.buffer == nil) throw_error("mps::decomposition: failed to set up the pass");
      set_buffer(enc, b, slot++);
    }
    [enc setBytes:&params length:sizeof(params) atIndex:slot];
    const NSUInteger width = std::min<NSUInteger>(threads, pso.maxTotalThreadsPerThreadgroup);
    [enc dispatchThreadgroups:MTLSizeMake(1, 1, 1) threadsPerThreadgroup:MTLSizeMake(width, 1, 1)];
    [enc endEncoding];
    submit_command_buffer_mm(cb, 1);
    for (const Series* s : buffers) device_wrote_mm(*s, cb);
  }
}

} // namespace

bool supports_qr(const Series& a) noexcept { return float_matrix_(a); }

QrRaw qr_raw(const Series& a, bool reduced) {
  if (!float_matrix_(a)) throw_error("mps::qr: expected a non-empty float32 matrix on the GPU");
  const std::int64_t m = a.sizes()[0], n = a.sizes()[1], k = std::min(m, n);
  const std::int64_t qc = reduced ? k : m, rr = reduced ? k : m;
  Series work = a.contiguous().clone();
  Series q = fresh_({m, qc});
  Series tau = fresh_({k});
  Series r = fresh_({rr, n});
  const QrParams params{static_cast<std::uint32_t>(m), static_cast<std::uint32_t>(n), static_cast<std::uint32_t>(qc),
                        static_cast<std::uint32_t>(rr)};
  run_one_group_("qr_house", {&work, &q, &tau, &r}, params, 256);
  return {q, r};
}

bool supports_svd(const Series& at) noexcept { return float_matrix_(at); }

JacobiSvdRaw svd_raw(const Series& at) {
  if (!float_matrix_(at)) throw_error("mps::svd: expected a non-empty float32 matrix on the GPU");
  const std::int64_t n = at.sizes()[0], m = at.sizes()[1];
  Series ut = at.contiguous().clone();
  Series vt = fresh_({n, n});
  Series s = fresh_({n});
  const JParams params{static_cast<std::uint32_t>(m), static_cast<std::uint32_t>(n),
                       static_cast<std::uint32_t>(n + (n % 2)), 40u, 5e-7f};
  run_one_group_("jacobi_svd", {&ut, &vt, &s}, params, 512);
  return {ut, s, vt};
}

bool supports_eigh(const Series& a) noexcept {
  return float_matrix_(a) && a.sizes()[0] == a.sizes()[1];
}

EighRaw eigh_raw(const Series& a) {
  if (!supports_eigh(a)) throw_error("mps::eigh: expected a non-empty square float32 matrix on the GPU");
  const std::int64_t n = a.sizes()[0];
  Series work = a.contiguous().clone();
  Series vt = fresh_({n, n});
  Series w = fresh_({n});
  const JParams params{static_cast<std::uint32_t>(n), static_cast<std::uint32_t>(n),
                       static_cast<std::uint32_t>(n + (n % 2)), 40u, 1e-7f};
  run_one_group_("jacobi_eigh", {&work, &vt, &w}, params, 512);
  return {w, vt};
}

} // namespace pluss::codem::native::mps
