// The special functions on the device: the same scalar code the CPU runs (compat/SpecialMath.h), in double.
#include "CodeM/native/cuda/SpecialOps.h"

#include "CodeM/compat/SpecialMath.h"
#include "CodeM/core/Series.h"
#include "CodeM/core/Storage.h"
#include "CodeM/native/cuda/Device.h"

namespace pluss::codem::native::cuda {
namespace {

__device__ double one_(Special op, double x, double y, double p) {
  namespace sp = pluss::codem::special;
  const double rounded = nearbyint(p);
  switch (op) {
    case Special::ErfInv: return sp::erfinv_approx(x);
    case Special::ErfcInv: return sp::erfcinv_approx(x);
    case Special::I0: return sp::i0_scalar(x);
    case Special::I1: return sp::i1_scalar(x);
    case Special::IntegerBesselI: return sp::integer_bessel_i_scalar_(static_cast<std::int64_t>(p), x);
    case Special::Sinc: return sp::sinc_scalar(x);
    case Special::Digamma: return sp::digamma_scalar(x);
    case Special::Polygamma: {  // psi^(n)(x) = (-1)^(n+1) n! zeta(n+1, x)
      const std::int64_t n = static_cast<std::int64_t>(p);
      double fact = 1.0;
      for (std::int64_t i = 2; i <= n; ++i) fact *= static_cast<double>(i);
      return ((n + 1) % 2 == 0 ? 1.0 : -1.0) * fact * sp::hurwitz_zeta_scalar(p + 1.0, x);
    }
    case Special::Airy: return sp::airy_ai_scalar(x);
    case Special::BesselJ: return sp::bessel_j_series(p, x);
    case Special::BesselY:
      if (fabs(p - rounded) <= 1e-12) {
        // the pole at zero is set here, as on the CPU
        if (x == 0.0) return rounded < 0.0 && fmod(rounded, 2.0) != 0.0 ? HUGE_VAL : -HUGE_VAL;
        return yn(static_cast<int>(rounded), x);
      }
      if (isnan(x) || x < 0.0) return NAN;
      if (x == 0.0) return -HUGE_VAL;
      if (isinf(x)) return 0.0;
      return sp::bessel_real_order_('y', p, x);
    case Special::BesselI: return sp::bessel_i_series(p, x);
    case Special::BesselK: return sp::bessel_k_integral(p, x);
    case Special::MvLGamma: return sp::mvlgamma_scalar(x, static_cast<std::int64_t>(p));
    case Special::Zeta: return sp::hurwitz_zeta_scalar(x, y);
    case Special::IGamma: return sp::igamma_p_scalar(x, y);
    case Special::IGammaC: return 1.0 - sp::igamma_p_scalar(x, y);
    case Special::SignBit: return signbit(x) ? 1.0 : 0.0;
    case Special::NextAfter: return nextafter(x, y);
    case Special::FrexpMantissa: {
      int e = 0;
      return frexp(x, &e);
    }
    case Special::FrexpExponent: {
      int e = 0;
      frexp(x, &e);
      return e;
    }
    case Special::NextAfterF: return nextafterf(static_cast<float>(x), static_cast<float>(y));
  }
  return NAN;
}

// a, b < m < 2^63, so no sum here overflows
__device__ std::uint64_t mulmod_(std::uint64_t a, std::uint64_t b, std::uint64_t m) {
  std::uint64_t r = 0;
  while (b != 0) {
    if (b & 1) { r += a; if (r >= m) r -= m; }
    a += a; if (a >= m) a -= m;
    b >>= 1;
  }
  return r;
}

// Miller-Rabin with bases that are exact for every 64-bit value.
__device__ bool is_prime_(std::int64_t value) {
  if (value <= 1) return false;
  const std::uint64_t n = static_cast<std::uint64_t>(value);
  const unsigned small[12] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};
  for (int i = 0; i < 12; ++i) {
    if (n % small[i] == 0) return n == small[i];
  }
  if (n < 1369) return true;
  std::uint64_t d = n - 1;
  int s = 0;
  while ((d & 1) == 0) { d >>= 1; ++s; }
  for (int i = 0; i < 12; ++i) {
    std::uint64_t x = 1, base = small[i], e = d;
    while (e != 0) {
      if (e & 1) x = mulmod_(x, base, n);
      base = mulmod_(base, base, n);
      e >>= 1;
    }
    if (x == 1 || x == n - 1) continue;
    bool composite = true;
    for (int r = 1; r < s && composite; ++r) {
      x = mulmod_(x, x, n);
      if (x == n - 1) composite = false;
    }
    if (composite) return false;
  }
  return true;
}

__device__ std::int64_t least_factor_(std::int64_t value) {
  if (value == 0) return 0;
  const std::uint64_t x = value < 0 ? 0 - static_cast<std::uint64_t>(value) : static_cast<std::uint64_t>(value);
  if (x == 1) return 1;
  if (x % 2 == 0) return 2;
  if (x % 3 == 0) return 3;
  if (is_prime_(static_cast<std::int64_t>(x))) return static_cast<std::int64_t>(x);
  for (std::uint64_t d = 5; d <= x / d; d += 6) {
    if (x % d == 0) return static_cast<std::int64_t>(d);
    if (x % (d + 2) == 0) return static_cast<std::int64_t>(d + 2);
  }
  return static_cast<std::int64_t>(x);
}

// As the CPU loops: gcd is of the magnitudes, lcm is |a / gcd * b| with two's-complement wrap.
__device__ std::int64_t one_(Integer op, std::int64_t a, std::int64_t b) {
  if (op == Integer::ShiftLeft) return a << b;
  if (op == Integer::ShiftRight) return a >> b;
  if (op == Integer::IsPrime) return is_prime_(a) ? 1 : 0;
  if (op == Integer::LeastFactor) return least_factor_(a);
  const std::uint64_t ua = a < 0 ? 0 - static_cast<std::uint64_t>(a) : static_cast<std::uint64_t>(a);
  const std::uint64_t ub = b < 0 ? 0 - static_cast<std::uint64_t>(b) : static_cast<std::uint64_t>(b);
  std::uint64_t x = ua, y = ub;
  while (y != 0) {
    const std::uint64_t t = x % y;
    x = y;
    y = t;
  }
  if (op == Integer::Gcd) return static_cast<std::int64_t>(x);
  std::int64_t r = x == 0 ? 0 : static_cast<std::int64_t>((ua / x) * ub);
  if (r < 0) r = static_cast<std::int64_t>(0 - static_cast<std::uint64_t>(r));
  return r;
}

}  // namespace

bool run_integer(Integer op, const Series& x, const Series& y, Series& out) {
  for (const Series* s : {&x, &y, static_cast<const Series*>(&out)}) {
    if (s->platform() != Platform::CUDA || s->scalar_type() != ScalarType::Int64 || !s->is_contiguous() ||
        s->numel() != out.numel()) {
      return false;
    }
  }
  const std::int64_t* first = device::data<const std::int64_t>(x);
  const std::int64_t* second = device::data<const std::int64_t>(y);
  std::int64_t* to = device::data<std::int64_t>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) { to[i] = one_(op, first[i], second[i]); });
  return true;
}

bool run_special(Special op, const Series& x, const Series& y, double p, Series& out) {
  const bool pair = op == Special::Zeta || op == Special::IGamma || op == Special::IGammaC || op == Special::NextAfter ||
      op == Special::NextAfterF;
  for (const Series* s : {&x, pair ? &y : &x, static_cast<const Series*>(&out)}) {
    if (s->platform() != Platform::CUDA || s->scalar_type() != ScalarType::Float64 || !s->is_contiguous() ||
        s->numel() != out.numel()) {
      return false;
    }
  }
  const double* first = device::data<const double>(x);
  const double* second = pair ? device::data<const double>(y) : first;
  double* to = device::data<double>(out);
  device::each(out.numel(), [=] __device__ (std::int64_t i) { to[i] = one_(op, first[i], second[i], p); });
  return true;
}

}  // namespace pluss::codem::native::cuda
