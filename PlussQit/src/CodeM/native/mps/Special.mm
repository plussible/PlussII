#include "CodeM/native/mps/Special.h"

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

// The scalar functions of compat/SpecialMath.h that stay accurate in float32, with thresholds suited to float.
constexpr const char* kSpecialSrc = R"metal(
#include <metal_stdlib>
using namespace metal;

constant float kPi = 3.14159265358979f;
constant float kInf = INFINITY;

struct SpecialParams { uint op; uint n; float p; float pad; };

inline float lgamma_pos(float x) {  // x > 0: Stirling series after shifting the argument past 8
  float shift = 0.0f;
  while (x < 8.0f) { shift += log(x); x += 1.0f; }
  const float inv = 1.0f / x, inv2 = inv * inv;
  return (x - 0.5f) * log(x) - x + 0.91893853320467f + inv * (1.0f / 12.0f - inv2 * (1.0f / 360.0f - inv2 * (1.0f / 1260.0f))) - shift;
}

// Single-precision inverse error function (rational approximation in w = -log(1 - x^2)).
inline float erfinv_f(float x) {
  if (isnan(x) || fabs(x) > 1.0f) return NAN;
  if (fabs(x) == 1.0f) return copysign(kInf, x);
  float w = -log((1.0f - x) * (1.0f + x));
  float p;
  if (w < 5.0f) {
    w -= 2.5f;
    p = 2.81022636e-08f;
    p = 3.43273939e-07f + p * w;
    p = -3.5233877e-06f + p * w;
    p = -4.39150654e-06f + p * w;
    p = 0.00021858087f + p * w;
    p = -0.00125372503f + p * w;
    p = -0.00417768164f + p * w;
    p = 0.246640727f + p * w;
    p = 1.50140941f + p * w;
  } else {
    w = sqrt(w) - 3.0f;
    p = -0.000200214257f;
    p = 0.000100950558f + p * w;
    p = 0.00134934322f + p * w;
    p = -0.00367342844f + p * w;
    p = 0.00573950773f + p * w;
    p = -0.0076224613f + p * w;
    p = 0.00943887047f + p * w;
    p = 1.00167406f + p * w;
    p = 2.83297682f + p * w;
  }
  return p * x;
}

inline float erfcinv_f(float y) {
  if (isnan(y)) return y;
  if (y < 0.0f || y > 2.0f) return NAN;
  if (y == 0.0f) return kInf;
  if (y == 2.0f) return -kInf;
  return erfinv_f(1.0f - y);
}

inline float digamma_pos(float x) {
  float y = 0.0f;
  while (x < 10.0f) { y -= 1.0f / x; x += 1.0f; }
  const float inv = 1.0f / x, inv2 = inv * inv;
  return y + log(x) - 0.5f * inv -
         inv2 * (1.0f / 12.0f - inv2 * (1.0f / 120.0f - inv2 * (1.0f / 252.0f - inv2 * (1.0f / 240.0f - inv2 * (1.0f / 132.0f)))));
}

inline float digamma_f(float x) {
  if (isnan(x)) return x;
  if (x == 0.0f) return copysign(kInf, -x);
  if (x < 0.0f) {
    if (x == trunc(x)) return NAN;
    const float r = x - trunc(x);
    return digamma_pos(1.0f - x) - kPi / tan(kPi * r);
  }
  return digamma_pos(x);
}

constant float kZetaA[12] = {12.0f, -720.0f, 30240.0f, -1209600.0f, 47900160.0f, -1.8924375803183791606e9f, 7.47242496e10f,
                             -2.950130727918164224e12f, 1.1646782814350067249e14f, -4.5979787224074726105e15f,
                             1.8152105401943546773e17f, -7.1661652561756670113e18f};

// Hurwitz zeta(x, q) = sum (q + k)^-x for x > 1, q > 0, by Euler-Maclaurin acceleration.
inline float zeta_f(float x, float q) {
  if (isnan(x) || isnan(q)) return NAN;
  if (x == 1.0f) return kInf;
  if (x < 1.0f) return NAN;
  if (q <= 0.0f) {
    if (q == floor(q)) return kInf;
    if (x != floor(x)) return NAN;
  }
  const float eps = 5.96e-8f;
  float s = pow(q, -x);
  float a = q;
  int i = 0;
  float b = 0.0f;
  while (i < 9 || a <= 9.0f) {
    i += 1;
    a += 1.0f;
    b = pow(a, -x);
    s += b;
    if (fabs(b / s) < eps) return s;
  }
  const float w = a;
  s += b * w / (x - 1.0f);
  s -= 0.5f * b;
  a = 1.0f;
  float k = 0.0f;
  for (int j = 0; j < 12; ++j) {
    a *= x + k;
    b /= w;
    const float t = a * b / kZetaA[j];
    s += t;
    if (fabs(t / s) < eps) return s;
    k += 1.0f;
    a *= x + k;
    b /= w;
    k += 1.0f;
  }
  return s;
}

inline float igamma_p_f(float a, float x) {
  if (a < 0.0f || x < 0.0f || isnan(a) || isnan(x)) return NAN;
  if (a == 0.0f) return x > 0.0f ? 1.0f : NAN;
  if (x == 0.0f) return 0.0f;
  if (isinf(x)) return 1.0f;
  if (isinf(a)) return 0.0f;
  const int itmax = 512;
  const float eps = 1e-7f, fpmin = 1e-30f;
  const float gln = lgamma_pos(a);
  if (x < a + 1.0f) {
    float ap = a, del = 1.0f / a, sum = del;
    for (int n = 1; n <= itmax; ++n) {
      ap += 1.0f;
      del *= x / ap;
      sum += del;
      if (fabs(del) < fabs(sum) * eps) break;
    }
    return sum * exp(-x + a * log(x) - gln);
  }
  float b = x + 1.0f - a, c = 1.0f / fpmin, d = 1.0f / b, h = d;
  for (int i = 1; i <= itmax; ++i) {
    const float an = -float(i) * (float(i) - a);
    b += 2.0f;
    d = an * d + b;
    if (fabs(d) < fpmin) d = fpmin;
    c = b + an / c;
    if (fabs(c) < fpmin) c = fpmin;
    d = 1.0f / d;
    const float del = d * c;
    h *= del;
    if (fabs(del - 1.0f) < eps) break;
  }
  return 1.0f - exp(-x + a * log(x) - gln) * h;
}

// Modified Bessel function of the first kind, order 0 or 1: the power series for |x| <= 30, the large-argument expansion beyond.
inline float bessel_i01(int nu, float x) {
  if (isnan(x)) return x;
  const float ax = fabs(x);
  float r;
  if (ax <= 30.0f) {
    const float q = 0.25f * x * x;
    float term = nu == 0 ? 1.0f : 0.5f * ax;
    float sum = term;
    for (int k = 1; k < 300; ++k) {
      term *= q / (float(k) * float(k + nu));
      sum += term;
      if (term < sum * 1e-8f) break;
    }
    r = sum;
  } else {
    const float mu = 4.0f * float(nu * nu);
    float term = 1.0f, sum = 1.0f;
    for (int k = 1; k < 30; ++k) {
      const float odd = 2.0f * float(k) - 1.0f;
      term *= -(mu - odd * odd) / (float(k) * 8.0f * ax);
      sum += term;
      if (fabs(term) < 1e-8f * fabs(sum)) break;
    }
    r = exp(ax) / sqrt(2.0f * kPi * ax) * sum;
  }
  return (nu == 1 && x < 0.0f) ? -r : r;
}

inline float integer_bessel_i(int n, float x) {
  if (n == 0) return bessel_i01(0, x);
  if (n == 1) return bessel_i01(1, x);
  if (x == 0.0f) return 0.0f;
  const float hx = 0.5f * fabs(x);
  float term = exp(float(n) * log(hx) - lgamma_pos(float(n + 1)));
  float total = term;
  const float h2 = hx * hx;
  for (int k = 1; k <= 2000; ++k) {
    term *= h2 / (float(k) * float(k + n));
    total += term;
    if (isinf(total) || fabs(term) <= fabs(total) * 1e-7f) break;
  }
  return (x < 0.0f && (n % 2 != 0)) ? -total : total;
}

kernel void special_f32(const device float* x [[buffer(0)]], const device float* y [[buffer(1)]],
                        device float* out [[buffer(2)]], constant SpecialParams& sp [[buffer(3)]],
                        uint gid [[thread_position_in_grid]]) {
  if (gid >= sp.n) return;
  const float v = x[gid];
  float r = NAN;
  switch (sp.op) {
    case 0: r = erfinv_f(v); break;
    case 1: r = erfcinv_f(v); break;
    case 2: r = bessel_i01(0, v); break;
    case 3: r = bessel_i01(1, v); break;
    case 4: r = integer_bessel_i(int(sp.p), v); break;
    case 5: { const float t = kPi * v; r = v == 0.0f ? 1.0f : precise::sin(t) / t; break; }
    case 6: r = digamma_f(v); break;
    case 7: {
      const int n = int(sp.p);
      if (n == 0) { r = digamma_f(v); break; }
      float fact = 1.0f;
      for (int i = 2; i <= n; ++i) fact *= float(i);
      r = ((n + 1) % 2 == 0 ? 1.0f : -1.0f) * fact * zeta_f(sp.p + 1.0f, v);
      break;
    }
    case 8: r = zeta_f(v, y[gid]); break;
    case 9: r = igamma_p_f(v, y[gid]); break;
    case 10: r = 1.0f - igamma_p_f(v, y[gid]); break;
    case 11: { int e; r = frexp(v, e); break; }
  }
  out[gid] = r;
}

kernel void frexp_exponent(const device float* x [[buffer(0)]], device int* out [[buffer(1)]],
                           constant SpecialParams& sp [[buffer(2)]], uint gid [[thread_position_in_grid]]) {
  if (gid >= sp.n) return;
  int e = 0;
  (void)frexp(x[gid], e);
  out[gid] = isfinite(x[gid]) ? e : 0;
}
)metal";

struct SpecialParams { std::uint32_t op; std::uint32_t n; float p; float pad; };

id<MTLComputePipelineState> special_pipeline_(const char* name) {
  static std::mutex guard;
  static id<MTLLibrary> library = nil;
  static NSMutableDictionary<NSString*, id<MTLComputePipelineState>>* made = nil;
  const std::lock_guard<std::mutex> lock(guard);
  NSError* error = nil;
  if (library == nil) {
    library = [shared_device_mm() newLibraryWithSource:[NSString stringWithUTF8String:kSpecialSrc] options:nil error:&error];
    if (library == nil) throw_error(std::string("mps::special: could not compile the special function kernels: ") + (error != nil ? [[error localizedDescription] UTF8String] : ""));
    made = [NSMutableDictionary new];
  }
  NSString* key = [NSString stringWithUTF8String:name];
  if (made[key] == nil) {
    id<MTLFunction> fn = [library newFunctionWithName:key];
    if (fn == nil) throw_error("mps::special: could not build the special function kernel");
    made[key] = [shared_device_mm() newComputePipelineStateWithFunction:fn error:&error];
    if (made[key] == nil) throw_error("mps::special: could not build the special function kernel");
  }
  return made[key];
}

} // namespace

bool supports_special(Special) noexcept { return true; }

bool run_special(Special op, const Series& x, const Series& y, double p, Series& out) {
  if (x.platform() != Platform::MPS || x.scalar_type() != ScalarType::Float32 || !x.is_contiguous()) return false;
  if (x.numel() != out.numel() || (y.defined() && y.numel() != x.numel())) return false;
  const bool exponent = op == Special::FrexpExponent;
  if (out.scalar_type() != (exponent ? ScalarType::Int32 : ScalarType::Float32)) return false;
  const std::int64_t n = x.numel();
  if (n == 0) return true;
  if (n > 0xffffffffLL) throw_error("mps::special: more than 2^32 elements");
  @autoreleasepool {
    id<MTLComputePipelineState> pso = special_pipeline_(exponent ? "frexp_exponent" : "special_f32");
    const Bound x_buf = bind_read_mm(x, static_cast<std::size_t>(n) * 4);
    const Bound y_buf = bind_read_mm(y.defined() ? y : x, static_cast<std::size_t>(n) * 4);
    const Bound out_buf = bind_write_mm(out, static_cast<std::size_t>(n) * 4);
    id<MTLCommandBuffer> cb = create_command_buffer_mm(shared_queue_mm());
    id<MTLComputeCommandEncoder> enc = create_compute_encoder_mm(cb);
    if (x_buf.buffer == nil || y_buf.buffer == nil || out_buf.buffer == nil || enc == nil) {
      throw_error("mps::special: failed to set up the pass");
    }
    const std::uint32_t code = op == Special::FrexpMantissa ? 11u : static_cast<std::uint32_t>(op);
    const SpecialParams params{code, static_cast<std::uint32_t>(n), static_cast<float>(p), 0.0f};
    [enc setComputePipelineState:pso];
    set_buffer(enc, x_buf, 0);
    if (exponent) {
      set_buffer(enc, out_buf, 1);
      [enc setBytes:&params length:sizeof(params) atIndex:2];
    } else {
      set_buffer(enc, y_buf, 1);
      set_buffer(enc, out_buf, 2);
      [enc setBytes:&params length:sizeof(params) atIndex:3];
    }
    [enc dispatchThreads:MTLSizeMake(static_cast<NSUInteger>(n), 1, 1)
        threadsPerThreadgroup:MTLSizeMake(std::min<NSUInteger>(256, pso.maxTotalThreadsPerThreadgroup), 1, 1)];
    [enc endEncoding];
    submit_command_buffer_mm(cb, n);
    device_wrote_mm(out, cb);
  }
  return true;
}

} // namespace pluss::codem::native::mps
