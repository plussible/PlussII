#include "CodeM/native/cuda/ElementwiseOps.h"

#include "CodeM/core/Storage.h"
#include "CodeM/native/cuda/Device.h"
#include <thrust/complex.h>

#include <cmath>
#include <cstdint>

namespace pluss::codem::native::cuda {
namespace {

// psi(x): iterative recurrence to x >= 6 then Bernoulli asymptotic tail, with
// the reflection formula for x <= 0. Matches the CPU digamma kernel.
__device__ inline double pluss_digamma_device_(double x) {
  if (isnan(x)) return x;
  double reflect = 0.0;
  if (x <= 0.0) {
    if (x == floor(x)) return nan("");
    const double kPi = 3.14159265358979323846;
    reflect = -kPi / tan(kPi * x);
    x = 1.0 - x;
  }
  double acc = 0.0;
  while (x < 6.0) {
    acc -= 1.0 / x;
    x += 1.0;
  }
  const double inv = 1.0 / x;
  const double inv2 = inv * inv;
  acc += log(x) - 0.5 * inv -
      inv2 * (1.0 / 12.0 - inv2 * (1.0 / 120.0 - inv2 * (1.0 / 252.0)));
  return acc + reflect;
}

template <typename T>
__device__ T unary_apply_(native::cpu::UnaryOpId op, T x) {
  switch (op) {
    case native::cpu::UnaryOpId::Neg:
      return -x;
    case native::cpu::UnaryOpId::Abs:
      return x < T(0) ? -x : x;
    case native::cpu::UnaryOpId::Sqrt:
      return static_cast<T>(sqrt(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Exp:
      return static_cast<T>(exp(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Log:
      return static_cast<T>(log(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Sin:
      return static_cast<T>(sin(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Cos:
      return static_cast<T>(cos(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Tanh:
      return static_cast<T>(tanh(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Tan:
      return static_cast<T>(tan(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Asin:
      return static_cast<T>(asin(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Acos:
      return static_cast<T>(acos(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Atan:
      return static_cast<T>(atan(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Sinh:
      return static_cast<T>(sinh(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Cosh:
      return static_cast<T>(cosh(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Floor:
      return static_cast<T>(floor(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Ceil:
      return static_cast<T>(ceil(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Round:
      return static_cast<T>(rint(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Trunc:
      return static_cast<T>(trunc(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Reciprocal:
      return T(1) / x;
    case native::cpu::UnaryOpId::Log1p:
      return static_cast<T>(log1p(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Expm1:
      return static_cast<T>(expm1(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Erf:
      return static_cast<T>(erf(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Erfc:
      return static_cast<T>(erfc(static_cast<double>(x)));
    case native::cpu::UnaryOpId::LGamma:
      return static_cast<T>(lgamma(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Digamma:
      return static_cast<T>(pluss_digamma_device_(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Asinh:
      return static_cast<T>(asinh(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Acosh:
      return static_cast<T>(acosh(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Atanh:
      return static_cast<T>(atanh(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Rsqrt:
      return T(1) / static_cast<T>(sqrt(static_cast<double>(x)));
  }
  return x;
}

template <>
__device__ float unary_apply_<float>(native::cpu::UnaryOpId op, float x) {
  switch (op) {
    case native::cpu::UnaryOpId::Neg:
      return -x;
    case native::cpu::UnaryOpId::Abs:
      return fabsf(x);
    case native::cpu::UnaryOpId::Sqrt:
      return sqrtf(x);
    case native::cpu::UnaryOpId::Exp:
      return expf(x);
    case native::cpu::UnaryOpId::Log:
      return logf(x);
    case native::cpu::UnaryOpId::Sin:
      return sinf(x);
    case native::cpu::UnaryOpId::Cos:
      return cosf(x);
    case native::cpu::UnaryOpId::Tanh:
      return tanhf(x);
    case native::cpu::UnaryOpId::Tan:
      return tanf(x);
    case native::cpu::UnaryOpId::Asin:
      return asinf(x);
    case native::cpu::UnaryOpId::Acos:
      return acosf(x);
    case native::cpu::UnaryOpId::Atan:
      return atanf(x);
    case native::cpu::UnaryOpId::Sinh:
      return sinhf(x);
    case native::cpu::UnaryOpId::Cosh:
      return coshf(x);
    case native::cpu::UnaryOpId::Floor:
      return floorf(x);
    case native::cpu::UnaryOpId::Ceil:
      return ceilf(x);
    case native::cpu::UnaryOpId::Round:
      return rintf(x);
    case native::cpu::UnaryOpId::Trunc:
      return truncf(x);
    case native::cpu::UnaryOpId::Reciprocal:
      return 1.0f / x;
    case native::cpu::UnaryOpId::Log1p:
      return log1pf(x);
    case native::cpu::UnaryOpId::Expm1:
      return expm1f(x);
    case native::cpu::UnaryOpId::Erf:
      return erff(x);
    case native::cpu::UnaryOpId::Erfc:
      return erfcf(x);
    case native::cpu::UnaryOpId::LGamma:
      return lgammaf(x);
    case native::cpu::UnaryOpId::Digamma:
      return static_cast<float>(pluss_digamma_device_(static_cast<double>(x)));
    case native::cpu::UnaryOpId::Asinh:
      return asinhf(x);
    case native::cpu::UnaryOpId::Acosh:
      return acoshf(x);
    case native::cpu::UnaryOpId::Atanh:
      return atanhf(x);
    case native::cpu::UnaryOpId::Rsqrt:
      return 1.0f / sqrtf(x);
  }
  return x;
}

template <typename T>
__device__ bool is_nan_(T x) { return x != x; }

// Exact and wrapping, as the CPU kernel: through double a large power would lose its low digits and saturate.
template <typename T>
__device__ T integer_pow_(T x, T y) {
  if constexpr (std::is_signed_v<T>) {
    if (y < 0) return x == 1 ? T(1) : x == static_cast<T>(-1) ? static_cast<T>((y & 1) ? -1 : 1) : T(0);
  }
  std::uint64_t acc = 1, base = static_cast<std::uint64_t>(x), exp = static_cast<std::uint64_t>(y);
  for (; exp > 0; exp >>= 1, base *= base) {
    if (exp & 1) acc *= base;
  }
  return static_cast<T>(acc);
}

// maximum and minimum pass a NaN on, as the CPU kernels do.
template <typename T>
__device__ T binary_apply_(native::cpu::BinaryOpId op, T a, T b) {
  switch (op) {
    case native::cpu::BinaryOpId::Add:
      return static_cast<T>(a + b);
    case native::cpu::BinaryOpId::Sub:
      return static_cast<T>(a - b);
    case native::cpu::BinaryOpId::Mul:
      return static_cast<T>(a * b);
    case native::cpu::BinaryOpId::Div:
      return static_cast<T>(a / b);
    case native::cpu::BinaryOpId::Pow:
      if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) return integer_pow_(a, b);
      return static_cast<T>(pow(static_cast<double>(a), static_cast<double>(b)));
    case native::cpu::BinaryOpId::Maximum:
      return is_nan_(a) ? a : is_nan_(b) ? b : a < b ? b : a;
    case native::cpu::BinaryOpId::Minimum:
      return is_nan_(a) ? a : is_nan_(b) ? b : b < a ? b : a;
    default:
      return T(0);
  }
}

template <>
__device__ float binary_apply_<float>(native::cpu::BinaryOpId op, float a, float b) {
  switch (op) {
    case native::cpu::BinaryOpId::Add:
      return a + b;
    case native::cpu::BinaryOpId::Sub:
      return a - b;
    case native::cpu::BinaryOpId::Mul:
      return a * b;
    case native::cpu::BinaryOpId::Div:
      return a / b;
    case native::cpu::BinaryOpId::Pow:
      return powf(a, b);
    case native::cpu::BinaryOpId::Maximum:
      return is_nan_(a) ? a : is_nan_(b) ? b : a < b ? b : a;
    case native::cpu::BinaryOpId::Minimum:
      return is_nan_(a) ? a : is_nan_(b) ? b : b < a ? b : a;
    default:
      return 0.0f;
  }
}

template <typename T>
__device__ bool compare_apply_(native::cpu::BinaryOpId op, T a, T b) {
  switch (op) {
    case native::cpu::BinaryOpId::Eq:
      return a == b;
    case native::cpu::BinaryOpId::Ne:
      return a != b;
    case native::cpu::BinaryOpId::Lt:
      return a < b;
    case native::cpu::BinaryOpId::Le:
      return a <= b;
    case native::cpu::BinaryOpId::Gt:
      return a > b;
    case native::cpu::BinaryOpId::Ge:
      return a >= b;
    default:
      return false;
  }
}

bool is_compare_op_(native::cpu::BinaryOpId op) {
  return op == native::cpu::BinaryOpId::Eq || op == native::cpu::BinaryOpId::Ne || op == native::cpu::BinaryOpId::Lt ||
      op == native::cpu::BinaryOpId::Le || op == native::cpu::BinaryOpId::Gt || op == native::cpu::BinaryOpId::Ge;
}

template <typename T>
void unary_(native::cpu::UnaryOpId op, const Series& a, Series& out) {
  const auto step = device::walk<1>(out.sizes(), {&a});
  const T* in = device::data<const T>(a);
  T* to = device::data<T>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[1];
    step.at(i, at);
    to[i] = unary_apply_(op, in[at[0]]);
  });
}

template <typename T, typename R, typename Apply>
void pairwise_(const Series& a, const Series& b, Series& out, Apply apply) {
  const auto step = device::walk<2>(out.sizes(), {&a, &b});
  const T* left = device::data<const T>(a);
  const T* right = device::data<const T>(b);
  R* to = device::data<R>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[2];
    step.at(i, at);
    to[i] = apply(left[at[0]], right[at[1]]);
  });
}

template <typename T>
void binary_(native::cpu::BinaryOpId op, const Series& a, const Series& b, Series& out) {
  if (is_compare_op_(op)) {
    pairwise_<T, bool>(a, b, out, [=] __device__ (T x, T y) { return compare_apply_(op, x, y); });
  } else {
    pairwise_<T, T>(a, b, out, [=] __device__ (T x, T y) { return binary_apply_(op, x, y); });
  }
}

template <typename T>
void where_(const Series& cond, const Series& a, const Series& b, Series& out) {
  const auto step = device::walk<3>(out.sizes(), {&cond, &a, &b});
  const bool* mask = device::data<const bool>(cond);
  const T* yes = device::data<const T>(a);
  const T* no = device::data<const T>(b);
  T* to = device::data<T>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[3];
    step.at(i, at);
    to[i] = mask[at[0]] ? yes[at[1]] : no[at[2]];
  });
}

// The complex forms of the unary and power functions, from the toolkit's complex type.
template <typename T>
__device__ device::Cx<T> complex_apply_(native::cpu::UnaryOpId op, device::Cx<T> x) {
  using U = native::cpu::UnaryOpId;
  const thrust::complex<T> z(x.re, x.im);
  thrust::complex<T> r = z;
  switch (op) {
    case U::Neg: r = thrust::complex<T>(-x.re, -x.im); break;
    case U::Sqrt: r = thrust::sqrt(z); break;
    case U::Exp: r = thrust::exp(z); break;
    case U::Log: r = thrust::log(z); break;
    case U::Sin: r = thrust::sin(z); break;
    case U::Cos: r = thrust::cos(z); break;
    case U::Tan: r = thrust::tan(z); break;
    case U::Sinh: r = thrust::sinh(z); break;
    case U::Cosh: r = thrust::cosh(z); break;
    case U::Tanh:  // far from zero the hyperbolics overflow, while the result is 1 or -1
      r = fabs(x.re) > T(22) ? thrust::complex<T>(copysign(T(1), x.re), copysign(T(0), sin(T(2) * x.im))) : thrust::tanh(z);
      break;
    case U::Reciprocal: r = thrust::complex<T>(T(1), T(0)) / z; break;
    default: break;
  }
  return device::Cx<T>{r.real(), r.imag()};
}

template <typename C>
void complex_unary_(native::cpu::UnaryOpId op, const Series& a, Series& out) {
  const auto step = device::walk<1>(out.sizes(), {&a});
  const C* in = device::data<const C>(a);
  C* to = device::data<C>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[1];
    step.at(i, at);
    to[i] = complex_apply_(op, in[at[0]]);
  });
}

template <typename C>
void complex_binary_(native::cpu::BinaryOpId op, const Series& a, const Series& b, Series& out) {
  if (is_compare_op_(op)) {
    pairwise_<C, bool>(a, b, out, [=] __device__ (C x, C y) {
      return (x.re == y.re && x.im == y.im) == (op == native::cpu::BinaryOpId::Eq);
    });
    return;
  }
  if (op == native::cpu::BinaryOpId::Pow) {
    pairwise_<C, C>(a, b, out, [=] __device__ (C x, C y) -> C {
      const auto r = thrust::pow(thrust::complex<decltype(x.re)>(x.re, x.im), thrust::complex<decltype(x.re)>(y.re, y.im));
      return C{r.real(), r.imag()};
    });
    return;
  }
  pairwise_<C, C>(a, b, out, [=] __device__ (C x, C y) -> C {
    switch (op) {
      case native::cpu::BinaryOpId::Add: return x + y;
      case native::cpu::BinaryOpId::Sub: return x - y;
      case native::cpu::BinaryOpId::Mul: return x * y;
      default: return x / y;
    }
  });
}

template <typename T>
void complex_part_(ComplexPart part, const Series& a, Series& out) {
  using C = device::Cx<T>;
  const auto step = device::walk<1>(out.sizes(), {&a});
  const C* in = device::data<const C>(a);
  if (part == ComplexPart::Conj) {
    C* to = device::data<C>(out);
    device::each(out.numel(), [=] __device__ (std::int64_t i) {
      std::int64_t at[1];
      step.at(i, at);
      to[i] = C{in[at[0]].re, -in[at[0]].im};
    });
    return;
  }
  T* to = device::data<T>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[1];
    step.at(i, at);
    const C z = in[at[0]];
    to[i] = part == ComplexPart::Abs ? device::magnitude(z)
        : part == ComplexPart::Angle ? device::argument(z)
        : part == ComplexPart::Real ? z.re
                                    : z.im;
  });
}

// Conversion: a real number becomes (x, 0), a complex one gives up its imaginary part, and Bool asks whether
// either part is nonzero.
template <typename From, typename To>
__device__ To converted_(From x) {
  if constexpr (device::is_complex<From>::value && device::is_complex<To>::value) {
    return To{static_cast<decltype(To::re)>(x.re), static_cast<decltype(To::re)>(x.im)};
  } else if constexpr (device::is_complex<To>::value) {
    return To{static_cast<decltype(To::re)>(x), 0};
  } else if constexpr (std::is_same_v<To, bool>) {
    return x.re != 0 || x.im != 0;
  } else {
    return static_cast<To>(x.re);
  }
}

// nvcc: a __device__ lambda may not first capture a variable inside `if constexpr`, hence converted_() above.
template <typename From, typename To>
void complex_cast_(const Series& in, Series& out) {
  const auto step = device::walk<1>(out.sizes(), {&in});
  const From* from = device::data<const From>(in);
  To* to = device::data<To>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[1];
    step.at(i, at);
    to[i] = converted_<From, To>(from[at[0]]);
  });
}

template <typename T>
void clamp_(const Series& a, double low, double high, Series& out) {
  const auto step = device::walk<1>(out.sizes(), {&a});
  const T* in = device::data<const T>(a);
  T* to = device::data<T>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[1];
    step.at(i, at);
    const T x = in[at[0]];
    // A NaN stays NaN. The bounds are compared in double, so an infinite bound is no bound for an integer type.
    // min(max(x, low), high): with low above high every number becomes high.
    const bool under = static_cast<double>(x) < low;
    const T raised = under ? static_cast<T>(low) : x;
    to[i] = (under ? low : static_cast<double>(x)) > high ? static_cast<T>(high) : raised;
  });
}


// Half-precision elements are 16-bit patterns; arithmetic happens in Float32, so a cast to or from a half type is
// a conversion between the pattern and a float. Float16 rounds to nearest even, BFloat16 keeps the top 16 bits.
__host__ __device__ inline float bits_as_float_(std::uint32_t u) {
  union { std::uint32_t u; float f; } v;
  v.u = u;
  return v.f;
}
__host__ __device__ inline std::uint32_t float_as_bits_(float f) {
  union { std::uint32_t u; float f; } v;
  v.f = f;
  return v.u;
}
__host__ __device__ inline float half_to_float_(std::uint16_t h) {
  const std::uint32_t sign = static_cast<std::uint32_t>(h & 0x8000u) << 16;
  const std::uint32_t exp = (h >> 10) & 0x1Fu;
  const std::uint32_t mant = h & 0x03FFu;
  if (exp == 0) {
    if (mant == 0) return bits_as_float_(sign);
    std::uint32_t m = mant;
    std::int32_t e = -1;
    do { ++e; m <<= 1; } while ((m & 0x0400u) == 0);
    m &= 0x03FFu;
    return bits_as_float_(sign | (static_cast<std::uint32_t>(127 - 15 - e) << 23) | (m << 13));
  }
  if (exp == 31) return bits_as_float_(sign | 0x7F800000u | (mant << 13));
  return bits_as_float_(sign | ((exp + 112u) << 23) | (mant << 13));
}
__host__ __device__ inline std::uint16_t float_to_half_(float f) {
  const std::uint32_t x = float_as_bits_(f);
  const std::uint32_t sign = (x >> 16) & 0x8000u;
  const std::uint32_t mant = x & 0x007FFFFFu;
  const std::int32_t exp = static_cast<std::int32_t>((x >> 23) & 0xFFu);
  if (exp == 255) return static_cast<std::uint16_t>(mant == 0 ? (sign | 0x7C00u) : (sign | 0x7E00u));
  std::int32_t half_exp = exp - 127 + 15;
  if (half_exp >= 31) return static_cast<std::uint16_t>(sign | 0x7C00u);
  if (half_exp <= 0) {
    if (half_exp < -10) return static_cast<std::uint16_t>(sign);
    const std::uint32_t m = mant | 0x00800000u;
    const std::int32_t shift = 14 - half_exp;
    const std::uint32_t round_bit = 1u << (shift - 1);
    const bool sticky = (m & (round_bit - 1)) != 0;
    std::uint32_t mm = m >> shift;
    if ((m & round_bit) != 0 && (sticky || (mm & 1u))) mm += 1u;
    return static_cast<std::uint16_t>(sign | (mm & 0x03FFu));
  }
  std::uint32_t half_mant = mant >> 13;
  const std::uint32_t round_bit = (mant >> 12) & 1u;
  if (round_bit && ((mant & 0x1FFFu) != 0 || (half_mant & 1u))) {
    half_mant += 1u;
    if (half_mant == 0x0400u) {
      half_mant = 0;
      half_exp += 1;
      if (half_exp >= 31) return static_cast<std::uint16_t>(sign | 0x7C00u);
    }
  }
  return static_cast<std::uint16_t>(sign | (static_cast<std::uint32_t>(half_exp) << 10) | (half_mant & 0x03FFu));
}
__host__ __device__ inline float brain_to_float_(std::uint16_t b) { return bits_as_float_(static_cast<std::uint32_t>(b) << 16); }
__host__ __device__ inline std::uint16_t float_to_brain_(float f) {
  std::uint32_t u = float_as_bits_(f);
  if ((u & 0x7FFFFFFFu) > 0x7F800000u) return static_cast<std::uint16_t>((u >> 16) | 0x0040u);  // keep a NaN a NaN
  u += 0x7FFFu + ((u >> 16) & 1u);
  return static_cast<std::uint16_t>(u >> 16);
}

// Float32 -> half pattern (`to_half`), or half pattern -> Float32, over a possibly strided input.
void half_to_f32_(const Series& in, Series& out, bool brain) {
  const auto step = device::walk<1>(out.sizes(), {&in});
  const std::uint16_t* from = device::data<const std::uint16_t>(in);
  float* to = device::data<float>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[1];
    step.at(i, at);
    to[i] = brain ? brain_to_float_(from[at[0]]) : half_to_float_(from[at[0]]);
  });
}
void f32_to_half_(const Series& in, Series& out, bool brain) {
  const auto step = device::walk<1>(out.sizes(), {&in});
  const float* from = device::data<const float>(in);
  std::uint16_t* to = device::data<std::uint16_t>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[1];
    step.at(i, at);
    to[i] = brain ? float_to_brain_(from[at[0]]) : float_to_half_(from[at[0]]);
  });
}

bool is_half_(ScalarType t) { return t == ScalarType::Float16 || t == ScalarType::BFloat16; }

template <typename From, typename To>
void cast_(const Series& in, Series& out) {
  const auto step = device::walk<1>(out.sizes(), {&in});
  const From* from = device::data<const From>(in);
  To* to = device::data<To>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[1];
    step.at(i, at);
    to[i] = static_cast<To>(from[at[0]]);
  });
}

template <typename T>
void math_(MathOp op, const Series& a, const Series& b, Series& out) {
  pairwise_<T, T>(a, b, out, [=] __device__ (T x, T y) -> T {
    switch (op) {
      case MathOp::Log2: return static_cast<T>(log2(static_cast<double>(x)));
      case MathOp::Log10: return static_cast<T>(log10(static_cast<double>(x)));
      case MathOp::Exp2: return static_cast<T>(exp2(static_cast<double>(x)));
      case MathOp::Cbrt: return static_cast<T>(cbrt(static_cast<double>(x)));
      case MathOp::Atan2: return static_cast<T>(atan2(static_cast<double>(x), static_cast<double>(y)));
    }
    return x;
  });
}

template <typename Item>
void copy_(const Series& in, Series& out) {
  const auto step = device::walk<2>(out.sizes(), {&in, &out});
  const Item* from = device::data<const Item>(in);
  Item* to = device::data<Item>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) {
    std::int64_t at[2];
    step.at(i, at);
    to[at[1]] = from[at[0]];
  });
}

template <typename T>
void remainder_(const Series& a, const Series& b, Series& out, bool truncated) {
  pairwise_<T, T>(a, b, out, [=] __device__ (T x, T y) {
    const bool toward_zero = truncated;  // nvcc: not first captured inside `if constexpr`
    if constexpr (std::is_floating_point_v<T>) {
      T r = static_cast<T>(fmod(x, y));
      if (!toward_zero && r != T(0) && ((r < T(0)) != (y < T(0)))) r += y;
      return r;
    } else {
      if (y == T(0)) return T(0);
      T r = static_cast<T>(x % y);
      if constexpr (std::is_signed_v<T>) {
        if (!toward_zero && r != T(0) && ((r < T(0)) != (y < T(0)))) r = static_cast<T>(r + y);
      }
      return r;
    }
  });
}

template <typename T>
void bitwise_(BitwiseOp op, const Series& a, const Series& b, Series& out) {
  pairwise_<T, T>(a, b, out, [=] __device__ (T x, T y) {
    const BitwiseOp which = op;  // nvcc: not first captured inside `if constexpr`
    if constexpr (std::is_same_v<T, bool>) {
      return which == BitwiseOp::And ? x && y : which == BitwiseOp::Or ? x || y : which == BitwiseOp::Xor ? x != y : !x;
    } else {
      return static_cast<T>(which == BitwiseOp::And ? x & y : which == BitwiseOp::Or ? x | y : which == BitwiseOp::Xor ? x ^ y : ~x);
    }
  });
}

bool on_device_(const Series& s) {
  return s.platform() == Platform::CUDA && s.storage().location() == StorageLocation::CudaDevice;
}

} // namespace

bool run_unary_elementwise(native::cpu::UnaryOpId op, const Series& a, Series& out) noexcept {
  if (!on_device_(a) || !on_device_(out) || !out.is_contiguous() || a.scalar_type() != out.scalar_type()) return false;
  if (dtype_of(a.scalar_type()).is_complex()) {
    using U = native::cpu::UnaryOpId;
    if (!(op == U::Neg || op == U::Sqrt || op == U::Exp || op == U::Log || op == U::Sin || op == U::Cos || op == U::Tan ||
          op == U::Sinh || op == U::Cosh || op == U::Tanh || op == U::Reciprocal)) {
      return false;
    }
    return device::with_complex(a.scalar_type(), [&](auto tag) { complex_unary_<decltype(tag)>(op, a, out); });
  }
  return device::with_type(a.scalar_type(), [&](auto tag) { unary_<decltype(tag)>(op, a, out); });
}

bool run_binary_elementwise(native::cpu::BinaryOpId op, const Series& a, const Series& b, Series& out) noexcept {
  const ScalarType result = is_compare_op_(op) ? ScalarType::Bool : a.scalar_type();
  if (!on_device_(a) || !on_device_(b) || !on_device_(out) || !out.is_contiguous() ||
      a.scalar_type() != b.scalar_type() || out.scalar_type() != result) {
    return false;
  }
  if (complex_op_supported(op) &&
      device::with_complex(a.scalar_type(), [&](auto tag) { complex_binary_<decltype(tag)>(op, a, b, out); })) {
    return true;
  }
  return device::with_type(a.scalar_type(), [&](auto tag) { binary_<decltype(tag)>(op, a, b, out); });
}

bool run_where_elementwise(const Series& cond, const Series& a, const Series& b, Series& out) noexcept {
  if (!on_device_(cond) || !on_device_(a) || !on_device_(b) || !on_device_(out) || !out.is_contiguous() ||
      cond.scalar_type() != ScalarType::Bool || a.scalar_type() != out.scalar_type() ||
      b.scalar_type() != out.scalar_type()) {
    return false;
  }
  return device::with_item(out.scalar_type(), [&](auto tag) { where_<decltype(tag)>(cond, a, b, out); });
}

bool run_remainder(const Series& a, const Series& b, Series& out, bool truncated) noexcept {
  if (!on_device_(a) || !on_device_(b) || !on_device_(out) || !out.is_contiguous() ||
      a.scalar_type() != out.scalar_type() || b.scalar_type() != out.scalar_type() ||
      out.scalar_type() == ScalarType::Bool) {
    return false;
  }
  return device::with_type(out.scalar_type(), [&](auto tag) {
    if constexpr (!std::is_same_v<decltype(tag), bool>) remainder_<decltype(tag)>(a, b, out, truncated);
  });
}

bool run_bitwise(BitwiseOp op, const Series& a, const Series& b, Series& out) noexcept {
  if (!on_device_(a) || !on_device_(b) || !on_device_(out) || !out.is_contiguous() ||
      a.scalar_type() != out.scalar_type() || b.scalar_type() != out.scalar_type()) {
    return false;
  }
  bool done = false;
  device::with_type(out.scalar_type(), [&](auto tag) {
    if constexpr (std::is_integral_v<decltype(tag)>) {
      bitwise_<decltype(tag)>(op, a, b, out);
      done = true;
    }
  });
  return done;
}

bool run_clamp(const Series& a, double low, double high, Series& out) noexcept {
  if (!on_device_(a) || !on_device_(out) || !out.is_contiguous() || a.scalar_type() != out.scalar_type()) return false;
  return device::with_type(a.scalar_type(), [&](auto tag) { clamp_<decltype(tag)>(a, low, high, out); });
}

bool run_math(MathOp op, const Series& a, const Series& b, Series& out) noexcept {
  const ScalarType type = out.scalar_type();
  if (a.scalar_type() != type || b.scalar_type() != type || a.device_data() == nullptr || b.device_data() == nullptr ||
      out.device_data() == nullptr || !out.is_contiguous()) {
    return out.numel() == 0;
  }
  if (type == ScalarType::Float32) return math_<float>(op, a, b, out), true;
  if (type == ScalarType::Float64) return math_<double>(op, a, b, out), true;
  return false;
}

bool run_cast(const Series& in, Series& out) noexcept {
  if (!on_device_(in) || !on_device_(out) || !out.is_contiguous()) return false;
  if (is_half_(in.scalar_type()) || is_half_(out.scalar_type())) {
    // Through Float32 on the device: half -> Float32 -> target, or source -> Float32 -> half.
    if (in.scalar_type() == out.scalar_type()) return run_copy(in, out);
    try {
      Series wide = in;
      if (is_half_(in.scalar_type())) {
        if (out.scalar_type() == ScalarType::Float32) {
          half_to_f32_(in, out, in.scalar_type() == ScalarType::BFloat16);
          return true;
        }
        wide = pluss::codem::factory::empty(in.sizes(), ScalarType::Float32, Platform::CUDA);
        half_to_f32_(in, wide, in.scalar_type() == ScalarType::BFloat16);
        if (!is_half_(out.scalar_type())) return run_cast(wide, out);
      } else if (in.scalar_type() != ScalarType::Float32) {
        wide = pluss::codem::factory::empty(in.sizes(), ScalarType::Float32, Platform::CUDA);
        if (!run_cast(in, wide)) return false;
      }
      f32_to_half_(wide, out, out.scalar_type() == ScalarType::BFloat16);
      return true;
    } catch (...) {
      return false;
    }
  }
  bool done = false;
  device::with_type(in.scalar_type(), [&](auto from) {
    done = device::with_type(out.scalar_type(), [&](auto to) { cast_<decltype(from), decltype(to)>(in, out); }) ||
        device::with_complex(out.scalar_type(), [&](auto to) { complex_cast_<decltype(from), decltype(to)>(in, out); });
  });
  device::with_complex(in.scalar_type(), [&](auto from) {
    done = device::with_type(out.scalar_type(), [&](auto to) { complex_cast_<decltype(from), decltype(to)>(in, out); }) ||
        device::with_complex(out.scalar_type(), [&](auto to) { complex_cast_<decltype(from), decltype(to)>(in, out); });
  });
  return done;
}

bool run_complex_part(ComplexPart part, const Series& a, Series& out) noexcept {
  if (!on_device_(a) || !on_device_(out) || !out.is_contiguous()) return false;
  return device::with_complex(a.scalar_type(), [&](auto tag) { complex_part_<decltype(tag.re)>(part, a, out); });
}

bool run_copy(const Series& in, Series& out) noexcept {
  if (!on_device_(in) || !on_device_(out)) return false;
  switch (dtype_of(in.scalar_type()).itemsize) {
    case 1: copy_<std::uint8_t>(in, out); return true;
    case 2: copy_<std::uint16_t>(in, out); return true;
    case 4: copy_<std::uint32_t>(in, out); return true;
    case 8: copy_<std::uint64_t>(in, out); return true;
    case 16: copy_<device::Bytes16>(in, out); return true;
    default: return false;
  }
}

} // namespace pluss::codem::native::cuda
