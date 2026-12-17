#pragma once

// The scalar special functions, compiled for the host and for the GPU: the CPU loops and the CUDA kernels run the same
// code, so their results agree.

#include <cfloat>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>

#ifdef __CUDACC__
#define PLUSS_HD __host__ __device__
#else
#define PLUSS_HD
#endif

namespace pluss::codem::special {

#ifdef __CUDA_ARCH__
using Wide = double;  // the GPU has no extended precision
constexpr double kWideEps = DBL_EPSILON;
#else
using Wide = long double;
constexpr long double kWideEps = LDBL_EPSILON;
#endif

constexpr double kPi = 3.14159265358979323846;

PLUSS_HD inline double larger_(double a, double b) { return a < b ? b : a; }
PLUSS_HD inline int larger_(int a, int b) { return a < b ? b : a; }

PLUSS_HD inline double erfinv_approx(double x) {
  if (std::isnan(x)) return x;
  const double ax = std::abs(x);
  if (ax > 1.0) return NAN;
  if (ax == 1.0) return std::copysign(HUGE_VAL, x);

  // Rational initial approximations on the center and tails, followed by the
  // same two Newton corrections used by the established tensor implementation.
  double r;
  if (ax <= 0.7) {
    const double z = x * x;
    const double num = ((-0.140543331 * z + 0.914624893) * z - 1.645349621) * z + 0.886226899;
    const double den = (((0.012229801 * z - 0.329097515) * z + 1.442710462) * z - 2.118377725) * z + 1.0;
    r = x * num / den;
  } else {
    const double z = std::sqrt(-std::log((1.0 - ax) / 2.0));
    const double num = ((1.641345311 * z + 3.429567803) * z - 1.624906493) * z - 1.970840454;
    const double den = (1.637067800 * z + 3.543889200) * z + 1.0;
    r = std::copysign(num / den, x);
  }
  constexpr double two_over_sqrt_pi = 1.1283791670955126;
  for (int i = 0; i < 2; ++i) {
    const double err = std::erf(r) - x;
    r -= err / (two_over_sqrt_pi * std::exp(-r * r));
  }
  return r;
}

PLUSS_HD inline double erfcinv_approx(double y) {
  if (std::isnan(y)) return y;
  if (y < 0.0 || y > 2.0) return NAN;
  if (y == 0.0) return HUGE_VAL;
  if (y == 2.0) return -HUGE_VAL;
  return erfinv_approx(1.0 - y);
}

// Hurwitz zeta zeta(x, q) = sum_{k>=0} (q + k)^{-x}, for x > 1 and q > 0.
// Stirling/Euler-Maclaurin acceleration (Cephes `zeta`): a short direct sum
// pushes the argument past ~9, then an asymptotic correction with Bernoulli
// coefficients converges to full double precision in a handful of terms --
// far more accurate and far cheaper than a long naive partial sum.
PLUSS_HD inline double hurwitz_zeta_scalar(double x, double q) {
  if (std::isnan(x) || std::isnan(q)) return NAN;
  if (x == 1.0) return HUGE_VAL;
  if (x < 1.0) return NAN;
  if (q <= 0.0) {
    if (q == std::floor(q)) return HUGE_VAL;
    if (x != std::floor(x)) return NAN;
  }

  // A[i] = (2 i + 2)! / B_{2 i + 2}; the asymptotic tail terms are t = a*b/A[i].
  const double A[] = {
      12.0, -720.0, 30240.0, -1209600.0, 47900160.0,
      -1.8924375803183791606e9, 7.47242496e10, -2.950130727918164224e12,
      1.1646782814350067249e14, -4.5979787224074726105e15,
      1.8152105401943546773e17, -7.1661652561756670113e18};
  constexpr double kMachEps = 1.11022302462515654042e-16;

  double s = std::pow(q, -x);
  double a = q;
  int i = 0;
  double b = 0.0;
  while (i < 9 || a <= 9.0) {
    i += 1;
    a += 1.0;
    b = std::pow(a, -x);
    s += b;
    if (std::fabs(b / s) < kMachEps) return s;
  }

  const double w = a;
  s += b * w / (x - 1.0);
  s -= 0.5 * b;
  a = 1.0;
  double k = 0.0;
  for (int j = 0; j < 12; ++j) {
    a *= x + k;
    b /= w;
    const double t = a * b / A[j];
    s += t;
    if (std::fabs(t / s) < kMachEps) return s;
    k += 1.0;
    a *= x + k;
    b /= w;
    k += 1.0;
  }
  return s;
}

PLUSS_HD inline double airy_ai_scalar(double x) {
  constexpr double ai0 = 0.355028053887817239260;
  constexpr double aip0 = -0.258819403792806798405;
  if (std::isnan(x)) return x;
  if (std::isinf(x)) return NAN;
  if (x > 103.892) return 0.0;

  // The power series follows directly from Ai''(x) = x Ai(x). It is stable
  // through the central interval; asymptotic forms avoid cancellation in the
  // two tails.
  if (x >= -8.0 && x <= 8.0) {
    double c[192] = {};
    c[0] = ai0;
    c[1] = aip0;
    for (std::size_t n = 1; n + 2 < std::size_t{192}; ++n) {
      c[n + 2] = c[n - 1] /
          (static_cast<double>(n + 2) * static_cast<double>(n + 1));
    }
    double value = c[191];
    for (std::size_t n = std::size_t{192} - 1; n-- > 0;) value = value * x + c[n];
    return value;
  }

  if (x > 0.0) {
    const double z = 2.0 * x * std::sqrt(x) / 3.0;
    const double inv_z = 1.0 / z;
    const double correction = 1.0 - 5.0 * inv_z / 72.0 +
        385.0 * inv_z * inv_z / 10368.0;
    return std::exp(-z) * correction /
        (2.0 * std::sqrt(kPi) * std::pow(x, 0.25));
  }

  const double ax = -x;
  const double z = 2.0 * ax * std::sqrt(ax) / 3.0;
  const double phase = z + kPi / 4.0;
  const double inv_z = 1.0 / z;
  return (std::sin(phase) * (1.0 - 385.0 * inv_z * inv_z / 10368.0) -
          std::cos(phase) * 5.0 * inv_z / 72.0) /
      (std::sqrt(kPi) * std::pow(ax, 0.25));
}

// Bessel functions of real order for x > 0 and order >= 0: Temme's series below x = 2, Steed's continued fractions above
// (J, Y and I, K together), and the Hankel expansion for very large x.
namespace bessel_detail_ {
constexpr double kEps = 1e-16;
constexpr double kTiny = 1e-300;
constexpr double kXmin = 2.0;
constexpr int kMaxIt = 100000;

// 1/Gamma(1 + mu) and 1/Gamma(1 - mu) and the two combinations that stay finite as mu -> 0 (|mu| <= 1/2).
struct Gam { double gam1, gam2, gampl, gammi; };
PLUSS_HD inline Gam gam_pair_(double mu) {
  Gam g;
  g.gampl = 1.0 / std::tgamma(1.0 + mu);
  g.gammi = 1.0 / std::tgamma(1.0 - mu);
  g.gam2 = 0.5 * (g.gammi + g.gampl);
  if (std::abs(mu) < 0.1) {  // coefficients of 1 / Gamma(z): c2, c4, c6, c8, c10, c12
    const double m2 = mu * mu;
    g.gam1 = -(0.57721566490153286061 + m2 * (-0.042002635034095235 + m2 * (-0.042197734555544337 + m2 * (0.0072189432466630995 +
              m2 * (-0.00021524167411495097 + m2 * (-0.000020134854780788239))))));
  } else {
    g.gam1 = (g.gammi - g.gampl) / (2.0 * mu);
  }
  return g;
}

PLUSS_HD inline void jy_(double x, double xnu, double& rj, double& ry) {
  const double pi = 3.14159265358979323846;
  if (x > larger_(2000.0, 4.0 * xnu * xnu)) {  // Hankel expansion
    const double mu4 = 4.0 * xnu * xnu;
    double term = 1.0, P = 1.0, Q = 0.0;
    for (int k = 1; k < 60; ++k) {
      const double odd = 2.0 * k - 1.0;
      const double next = term * (mu4 - odd * odd) / (k * 8.0 * x);
      if (std::abs(next) > std::abs(term) && k > 2) break;
      term = next;
      const int r = k % 4;  // powers of i
      if (r == 1) Q += term; else if (r == 2) P -= term; else if (r == 3) Q -= term; else P += term;
      if (std::abs(term) < kEps) break;
    }
    const double chi = x - (0.5 * xnu + 0.25) * pi;
    const double amp = std::sqrt(2.0 / (pi * x));
    rj = amp * (P * std::cos(chi) - Q * std::sin(chi));
    ry = amp * (P * std::sin(chi) + Q * std::cos(chi));
    return;
  }
  const int nl = (x < kXmin ? static_cast<int>(xnu + 0.5) : larger_(0, static_cast<int>(xnu - x + 1.5)));
  const double xmu = xnu - nl, xmu2 = xmu * xmu;
  const double xi = 1.0 / x, xi2 = 2.0 * xi, w = xi2 / pi;
  int isign = 1;
  double h = xnu * xi; if (h < kTiny) h = kTiny;
  double b = xi2 * xnu, d = 0.0, c = h, del;
  for (int i = 1; i <= kMaxIt; ++i) {
    b += xi2; d = b - d; if (std::abs(d) < kTiny) d = kTiny;
    c = b - 1.0 / c; if (std::abs(c) < kTiny) c = kTiny;
    d = 1.0 / d; del = c * d; h = del * h; if (d < 0.0) isign = -isign;
    if (std::abs(del - 1.0) < kEps) break;
  }
  double rjl = isign * kTiny, rjpl = h * rjl;
  const double rjl1 = rjl;
  double fact = xnu * xi;
  for (int l = nl; l >= 1; --l) {
    const double rjtemp = fact * rjl + rjpl; fact -= xi; rjpl = fact * rjtemp - rjl; rjl = rjtemp;
  }
  if (rjl == 0.0) rjl = kEps;
  const double f = rjpl / rjl;
  double rjmu, rymu, rymup, ry1;
  if (x < kXmin) {
    const double x2 = 0.5 * x, pimu = pi * xmu;
    const double fct = (std::abs(pimu) < kEps ? 1.0 : pimu / std::sin(pimu));
    double dd = -std::log(x2); double e = xmu * dd;
    const double fact2 = (std::abs(e) < kEps ? 1.0 : std::sinh(e) / e);
    const Gam g = gam_pair_(xmu);
    double ff = 2.0 / pi * fct * (g.gam1 * std::cosh(e) + g.gam2 * fact2 * dd);
    e = std::exp(e);
    double p = e / (g.gampl * pi), q = 1.0 / (e * pi * g.gammi);
    const double pimu2 = 0.5 * pimu;
    const double fact3 = (std::abs(pimu2) < kEps ? 1.0 : std::sin(pimu2) / pimu2);
    const double r = pi * pimu2 * fact3 * fact3;
    double cc = 1.0; dd = -x2 * x2;
    double sum = ff + r * q, sum1 = p;
    for (int i = 1; i <= kMaxIt; ++i) {
      ff = (i * ff + p + q) / (i * i - xmu2); cc *= (dd / i); p /= (i - xmu); q /= (i + xmu);
      const double dl = cc * (ff + r * q); sum += dl;
      const double dl1 = cc * p - i * dl; sum1 += dl1;
      if (std::abs(dl) < (1.0 + std::abs(sum)) * kEps) break;
    }
    rymu = -sum; ry1 = -sum1 * xi2; rymup = xmu * xi * rymu - ry1;
    rjmu = w / (rymup - f * rymu);
  } else {
    double a = 0.25 - xmu2, p = -0.5 * xi, q = 1.0;
    const double br = 2.0 * x; double bi = 2.0;
    double fct = a * xi / (p * p + q * q);
    double cr = br + q * fct, ci = bi + p * fct, den = br * br + bi * bi;
    double dr = br / den, di = -bi / den;
    double dlr = cr * dr - ci * di, dli = cr * di + ci * dr;
    double temp = p * dlr - q * dli; q = p * dli + q * dlr; p = temp;
    for (int i = 2; i <= kMaxIt; ++i) {
      a += 2 * (i - 1); bi += 2.0;
      dr = a * dr + br; di = a * di + bi;
      if (std::abs(dr) + std::abs(di) < kTiny) dr = kTiny;
      fct = a / (cr * cr + ci * ci); cr = br + cr * fct; ci = bi - ci * fct;
      if (std::abs(cr) + std::abs(ci) < kTiny) cr = kTiny;
      den = dr * dr + di * di; dr /= den; di /= -den;
      dlr = cr * dr - ci * di; dli = cr * di + ci * dr;
      temp = p * dlr - q * dli; q = p * dli + q * dlr; p = temp;
      if (std::abs(dlr - 1.0) + std::abs(dli) < kEps) break;
    }
    const double gam = (p - f) / q;
    rjmu = std::sqrt(w / ((p - f) * gam + q));
    rjmu = std::copysign(rjmu, rjl);
    rymu = rjmu * gam; rymup = rymu * (p + q / gam); ry1 = xmu * xi * rymu - rymup;
  }
  rj = rjl1 * (rjmu / rjl);
  for (int i = 1; i <= nl; ++i) { const double rytemp = (xmu + i) * xi2 * ry1 - rymu; rymu = ry1; ry1 = rytemp; }
  ry = rymu;
}

PLUSS_HD inline void ik_(double x, double xnu, double& ri, double& rk) {
  const double pi = 3.14159265358979323846;
  const int nl = static_cast<int>(xnu + 0.5);
  const double xmu = xnu - nl, xmu2 = xmu * xmu;
  const double xi = 1.0 / x, xi2 = 2.0 * xi;
  double h = xnu * xi; if (h < kTiny) h = kTiny;
  double b = xi2 * xnu, d = 0.0, c = h;
  for (int i = 1; i <= kMaxIt; ++i) {
    b += xi2; d = 1.0 / (b + d); c = b + 1.0 / c;
    const double del = c * d; h = del * h;
    if (std::abs(del - 1.0) < kEps) break;
  }
  double ril = kTiny, ripl = h * ril;
  const double ril1 = ril;
  double fact = xnu * xi;
  for (int l = nl; l >= 1; --l) {
    const double ritemp = fact * ril + ripl; fact -= xi; ripl = fact * ritemp + ril; ril = ritemp;
  }
  const double f = ripl / ril;
  double rkmu, rk1;
  if (x < kXmin) {
    const double x2 = 0.5 * x, pimu = pi * xmu;
    const double fct = (std::abs(pimu) < kEps ? 1.0 : pimu / std::sin(pimu));
    double dd = -std::log(x2); double e = xmu * dd;
    const double fact2 = (std::abs(e) < kEps ? 1.0 : std::sinh(e) / e);
    const Gam g = gam_pair_(xmu);
    double ff = fct * (g.gam1 * std::cosh(e) + g.gam2 * fact2 * dd);
    double sum = ff; e = std::exp(e);
    double p = 0.5 * e / g.gampl, q = 0.5 / (e * g.gammi), cc = 1.0; dd = x2 * x2;
    double sum1 = p;
    for (int i = 1; i <= kMaxIt; ++i) {
      ff = (i * ff + p + q) / (i * i - xmu2); cc *= (dd / i); p /= (i - xmu); q /= (i + xmu);
      const double dl = cc * ff; sum += dl;
      sum1 += cc * (p - i * ff);
      if (std::abs(dl) < std::abs(sum) * kEps) break;
    }
    rkmu = sum; rk1 = sum1 * xi2;
  } else {
    double bb = 2.0 * (1.0 + x), dd = 1.0 / bb, hh = dd, delh = dd, q1 = 0.0, q2 = 1.0;
    const double a1 = 0.25 - xmu2;
    double q = a1, cc = a1, a = -a1, s = 1.0 + q * delh;
    for (int i = 2; i <= kMaxIt; ++i) {
      a -= 2 * (i - 1); cc = -a * cc / i;
      const double qnew = (q1 - bb * q2) / a; q1 = q2; q2 = qnew; q += cc * qnew;
      bb += 2.0; dd = 1.0 / (bb + a * dd); delh = (bb * dd - 1.0) * delh; hh += delh;
      const double dels = q * delh; s += dels;
      if (std::abs(dels / s) < kEps) break;
    }
    hh = a1 * hh;
    rkmu = std::sqrt(pi / (2.0 * x)) * std::exp(-x) / s;
    rk1 = rkmu * (xmu + x + 0.5 - hh) * xi;
  }
  const double rkmup = xmu * xi * rkmu - rk1;
  const double rimu = xi / (f * rkmu - rkmup);
  ri = (rimu * ril1) / ril;
  for (int i = 1; i <= nl; ++i) { const double rktemp = (xmu + i) * xi2 * rk1 + rkmu; rkmu = rk1; rk1 = rktemp; }
  rk = rkmu;
}
}  // namespace bessel_detail_

// J, Y, I, K of real order for x > 0; negative orders through the reflection formulas.
PLUSS_HD inline double bessel_real_order_(char kind, double nu, double x) {
  const double pi = 3.14159265358979323846;
  const double mu = std::abs(nu);
  if (kind == 'j' || kind == 'y') {
    double j, y;
    bessel_detail_::jy_(x, mu, j, y);
    if (nu >= 0.0) return kind == 'j' ? j : y;
    const double c = std::cos(mu * pi), s = std::sin(mu * pi);
    return kind == 'j' ? c * j - s * y : s * j + c * y;
  }
  double i, k;
  bessel_detail_::ik_(x, mu, i, k);
  if (kind == 'k') return k;
  if (nu >= 0.0) return i;
  return i + 2.0 / pi * std::sin(mu * pi) * k;
}

PLUSS_HD inline double bessel_j_series(double nu, double x) {
  const double rounded = std::nearbyint(nu);
  if (std::abs(nu - rounded) <= 1e-12 &&
      rounded >= static_cast<double>(INT_MIN) &&
      rounded <= static_cast<double>(INT_MAX)) {
    return ::jn(static_cast<int>(rounded), x);
  }
  if (std::isnan(x) || x < 0.0) return NAN;
  if (x == 0.0) return nu == 0.0 ? 1.0 : (nu > 0.0 ? 0.0 : HUGE_VAL);
  if (std::isinf(x)) return 0.0;
  return bessel_real_order_('j', nu, x);
}

PLUSS_HD inline double bessel_i_series(double nu, double x) {
  const double rounded = std::nearbyint(nu);
  const bool integer_order = std::abs(nu - rounded) <= 1e-12;
  if (x < 0.0 && !integer_order) return NAN;
  const double effective_order = integer_order ? std::abs(rounded) : nu;
  if (x == 0.0) return effective_order == 0.0 ? 1.0
      : (effective_order > 0.0 ? 0.0 : HUGE_VAL);
  const double ax = std::abs(x);
  if (std::isinf(ax)) return (x < 0.0 && (static_cast<long long>(std::llround(rounded)) & 1LL)) ? -HUGE_VAL : HUGE_VAL;
  if (ax >= 2.0) {
    double r = bessel_real_order_('i', effective_order, ax);
    if (x < 0.0 && (static_cast<long long>(std::llround(rounded)) & 1LL)) r = -r;
    return r;
  }
  double term = std::pow(0.5 * ax, effective_order) /
      std::tgamma(effective_order + 1.0);
  double acc = term;
  const double quarter_x2 = 0.25 * ax * ax;
  for (int m = 1; m < 512; ++m) {
    term *= quarter_x2 /
        (static_cast<double>(m) * (static_cast<double>(m) + effective_order));
    acc += term;
    if (std::abs(term) <= std::abs(acc) * 4.0 * DBL_EPSILON) break;
  }
  if (x < 0.0 && (static_cast<long long>(std::llround(rounded)) & 1LL)) acc = -acc;
  return acc;
}

PLUSS_HD inline double bessel_k_integral(double nu, double x) {
  if (std::isnan(x) || x < 0.0) return NAN;
  if (x == 0.0) return HUGE_VAL;
  if (std::isinf(x)) return 0.0;
  return bessel_real_order_('k', nu, x);
}

PLUSS_HD inline double digamma_scalar(double x) {
  if (std::isnan(x)) return x;
  if (x == 0.0) return std::copysign(HUGE_VAL, -x);
  if (x < 0.0) {
    if (x == std::trunc(x)) return NAN;
    double integral = 0.0;
    const double r = std::modf(x, &integral);
    return digamma_scalar(1.0 - x) - kPi / std::tan(kPi * r);
  }
  double y = 0.0;
  while (x < 10.0) {
    y -= 1.0 / x;
    x += 1.0;
  }
  // psi(x) ~ ln x - 1/(2x) - sum B_{2k} / (2k x^{2k}).
  const double inv = 1.0 / x;
  const double inv2 = inv * inv;
  y += std::log(x) - 0.5 * inv -
       inv2 * (1.0 / 12.0 -
               inv2 * (1.0 / 120.0 -
                       inv2 * (1.0 / 252.0 -
                               inv2 * (1.0 / 240.0 - inv2 * (1.0 / 132.0)))));
  return y;
}

// Modified Bessel function of the first kind, order 0 or 1, to double precision: the power series for |x| <= 30 (all terms positive,
// so no cancellation) and the large-argument asymptotic expansion beyond.
PLUSS_HD inline double bessel_i01_scalar_(int nu, double x) {
  if (std::isnan(x)) return x;
  const double ax = std::abs(x);
  double r;
  if (ax <= 30.0) {
    const double q = 0.25 * x * x;
    double term = nu == 0 ? 1.0 : 0.5 * ax;
    double sum = term;
    for (int k = 1; k < 300; ++k) {
      term *= q / (static_cast<double>(k) * (k + nu));
      sum += term;
      if (term < sum * 1e-17) break;
    }
    r = sum;
  } else {
    const double mu = 4.0 * nu * nu;
    double term = 1.0, sum = 1.0;
    for (int k = 1; k < 60; ++k) {
      const double odd = 2.0 * k - 1.0;
      term *= -(mu - odd * odd) / (static_cast<double>(k) * 8.0 * ax);
      sum += term;
      if (std::abs(term) < 1e-17 * std::abs(sum)) break;
    }
    r = std::exp(ax) / std::sqrt(2.0 * 3.14159265358979323846 * ax) * sum;
  }
  return (nu == 1 && x < 0) ? -r : r;
}

PLUSS_HD inline double i0_scalar(double x) { return bessel_i01_scalar_(0, x); }

PLUSS_HD inline double i1_scalar(double x) { return bessel_i01_scalar_(1, x); }

PLUSS_HD inline double integer_bessel_i_scalar_(std::int64_t n, double x) {
  if (n == 0) return i0_scalar(x);
  if (n == 1) return i1_scalar(x);
  if (x == 0.0) return 0.0;

  const Wide half = Wide(0.5) * std::abs(static_cast<Wide>(x));
  Wide term = std::exp(
      static_cast<Wide>(n) * std::log(half) -
      std::lgamma(static_cast<Wide>(n + 1)));
  Wide total = term;
  const Wide half_squared = half * half;
  for (std::int64_t k = 1; k <= 10000; ++k) {
    term *= half_squared /
        (static_cast<Wide>(k) * static_cast<Wide>(k + n));
    total += term;
    if (!std::isfinite(total) ||
        std::abs(term) <= std::abs(total) * kWideEps) {
      break;
    }
  }
  const double value = static_cast<double>(total);
  return x < 0.0 && (n % 2 != 0) ? -value : value;
}

PLUSS_HD inline double igamma_p_scalar(double a, double x) {
  if (a < 0.0 || x < 0.0 || std::isnan(a) || std::isnan(x)) {
    return NAN;
  }
  if (a == 0.0) return x > 0.0 ? 1.0 : NAN;  // P(0, x) = 1 for x > 0
  if (x == 0.0) return 0.0;
  if (std::isinf(x)) return 1.0;
  if (std::isinf(a)) return 0.0;
  constexpr int itmax = 512;
  constexpr double eps = 1e-12;
  constexpr double fpmin = 1e-300;

  const double gln = std::lgamma(a);
  if (x < a + 1.0) {
    double ap = a;
    double del = 1.0 / a;
    double sum = del;
    for (int n = 1; n <= itmax; ++n) {
      ap += 1.0;
      del *= x / ap;
      sum += del;
      if (std::abs(del) < std::abs(sum) * eps) {
        return sum * std::exp(-x + a * std::log(x) - gln);
      }
    }
    return sum * std::exp(-x + a * std::log(x) - gln);
  }

  double b = x + 1.0 - a;
  double c = 1.0 / fpmin;
  double d = 1.0 / b;
  double h = d;
  for (int i = 1; i <= itmax; ++i) {
    const double an = -static_cast<double>(i) * (static_cast<double>(i) - a);
    b += 2.0;
    d = an * d + b;
    if (std::abs(d) < fpmin) d = fpmin;
    c = b + an / c;
    if (std::abs(c) < fpmin) c = fpmin;
    d = 1.0 / d;
    const double del = d * c;
    h *= del;
    if (std::abs(del - 1.0) < eps) break;
  }
  return 1.0 - std::exp(-x + a * std::log(x) - gln) * h;
}

PLUSS_HD inline double sinc_scalar(double x) { return x == 0.0 ? 1.0 : std::sin(kPi * x) / (kPi * x); }

// log of the multivariate gamma function of order p, defined for x > (p - 1) / 2
PLUSS_HD inline double mvlgamma_scalar(double x, std::int64_t p) {
  if (!(x > 0.5 * static_cast<double>(p - 1))) return NAN;
  double acc = 0.25 * static_cast<double>(p) * static_cast<double>(p - 1) * std::log(kPi);
  for (std::int64_t j = 1; j <= p; ++j) acc += std::lgamma(x + 0.5 * (1.0 - static_cast<double>(j)));
  return acc;
}

}  // namespace pluss::codem::special
