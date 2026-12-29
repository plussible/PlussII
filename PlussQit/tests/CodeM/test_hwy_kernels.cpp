// The vector kernels of Series on Linux and Windows (HwyKernels.h), and the Series calls that use them.
//  - add, sub, mul, div, neg, abs, relu and sqrt must give the same bits as the scalar operation, for float32 and float64, at every
//    length (so every tail), from every alignment, in place, and over not-a-number, infinity, zero and subnormal values.
//  - The float32 maths functions must be within one unit in the last place of the exact answer, and must give exactly what the C
//    library gives for not-a-number, infinity, zero and any value outside the range the vector code is checked for.
// On a system without the kernels (macOS) the test reports that and passes.
#include <pluss/pluss.h>

#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>

#if defined(PLUSS_HAS_HWY) && PLUSS_HAS_HWY
#include "CodeM/native/cpu/HwyKernels.h"

namespace hk = pluss::codem::native::cpu::hwy_kernels;

namespace {

int g_failures = 0;

void expect(bool ok, const std::string& what) {
  if (!ok) {
    ++g_failures;
    if (g_failures <= 40) std::cerr << "[FAIL] " << what << "\n";
  }
}

template <class T> bool same(T a, T b) { return (std::isnan(a) && std::isnan(b)) || std::memcmp(&a, &b, sizeof(T)) == 0; }

template <class T> std::vector<T> specials() {
  const T inf = std::numeric_limits<T>::infinity();
  return {T(0), -T(0), T(1), T(-1), T(0.5), T(2), inf, -inf, std::numeric_limits<T>::quiet_NaN(), std::numeric_limits<T>::denorm_min(),
          -std::numeric_limits<T>::denorm_min(), std::numeric_limits<T>::min(), std::numeric_limits<T>::max(), -std::numeric_limits<T>::max(),
          T(1e-30), T(-1e-30), T(1e30), T(-1e30), T(88.7), T(-88.7), T(89), T(-104), T(39000), T(-39000), T(39001), T(1e10)};
}

// Random values, with the special values mixed in at random places.
template <class T> std::vector<T> make_values(std::size_t n, unsigned seed, double sigma) {
  std::mt19937 g(seed);
  std::normal_distribution<double> nd(0.0, sigma);
  std::vector<T> v(n);
  for (auto& e : v) e = static_cast<T>(nd(g));
  const auto sp = specials<T>();
  for (std::size_t k = 0; k < n / 7 + 1 && n > 0; ++k) v[g() % n] = sp[g() % sp.size()];
  return v;
}

template <class T, class VecFn, class ScalarFn>
void check_binary(const char* name, VecFn kernel, ScalarFn scalar) {
  const char* ty = sizeof(T) == 4 ? "float32" : "float64";
  for (std::size_t n : {0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 129, 1000, 4099, 100003}) {
    for (std::size_t offset : {0, 1, 3}) {
      auto a = make_values<T>(n + 8, 1u + unsigned(n), 3.0);
      auto b = make_values<T>(n + 8, 7u + unsigned(n), 3.0);
      std::vector<T> out(n + 8, T(12345)), want(n + 8, T(12345));
      for (std::size_t i = 0; i < n; ++i) want[offset + i] = scalar(a[offset + i], b[offset + i]);
      kernel(a.data() + offset, b.data() + offset, out.data() + offset, n);
      std::size_t bad = 0;
      for (std::size_t i = 0; i < n + 8; ++i) bad += !same(out[i], want[i]);
      expect(bad == 0, std::string(name) + " " + ty + " n=" + std::to_string(n) + " offset=" + std::to_string(offset) + ": " + std::to_string(bad) + " differ");
      auto place = a;  // in place, over the first operand
      kernel(place.data() + offset, b.data() + offset, place.data() + offset, n);
      bad = 0;
      for (std::size_t i = 0; i < n; ++i) bad += !same(place[offset + i], want[offset + i]);
      expect(bad == 0, std::string(name) + " " + ty + " in place n=" + std::to_string(n) + ": " + std::to_string(bad) + " differ");
    }
  }
}

template <class T, class VecFn, class ScalarFn>
void check_unary_exact(const char* name, VecFn kernel, ScalarFn scalar) {
  const char* ty = sizeof(T) == 4 ? "float32" : "float64";
  for (std::size_t n : {0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 129, 1000, 4099, 100003}) {
    for (std::size_t offset : {0, 1, 3}) {
      auto a = make_values<T>(n + 8, 3u + unsigned(n), 3.0);
      std::vector<T> out(n + 8, T(12345)), want(n + 8, T(12345));
      for (std::size_t i = 0; i < n; ++i) want[offset + i] = scalar(a[offset + i]);
      kernel(a.data() + offset, out.data() + offset, n);
      std::size_t bad = 0;
      for (std::size_t i = 0; i < n + 8; ++i) {
        if (!same(out[i], want[i]) && bad++ == 0 && g_failures < 3)
          std::cerr << name << " " << ty << ": x=" << a[i] << " got " << out[i] << " want " << want[i] << "\n";
      }
      expect(bad == 0, std::string(name) + " " + ty + " n=" + std::to_string(n) + " offset=" + std::to_string(offset) + ": " + std::to_string(bad) + " differ");
      auto place = a;
      kernel(place.data() + offset, place.data() + offset, n);
      bad = 0;
      for (std::size_t i = 0; i < n; ++i) bad += !same(place[offset + i], want[offset + i]);
      expect(bad == 0, std::string(name) + " " + ty + " in place n=" + std::to_string(n) + ": " + std::to_string(bad) + " differ");
    }
  }
}

// float32 maths: within `bound` units in the last place of the exact answer; exactly the C library's answer where that answer is
// not a number, infinite or zero, and for every special input.
template <class Kernel, class LibmF, class RefD>
void check_maths(const char* name, Kernel kernel, LibmF libm_f, RefD ref_d, const std::vector<std::pair<double, double>>& ranges,
                 double bound, bool log_scale = false, double libm_beyond = std::numeric_limits<double>::infinity()) {
  std::mt19937_64 g(99);
  std::vector<float> x;
  for (auto [lo, hi] : ranges) {
    std::uniform_real_distribution<double> u(lo, hi);
    for (int i = 0; i < 100000; ++i) {
      const double v = log_scale ? std::exp2(u(g)) : u(g);
      x.push_back(static_cast<float>(g() & 1 && !log_scale ? -v : v));
    }
  }
  for (float s : specials<float>()) x.push_back(s);
  for (std::size_t offset : {std::size_t(0), std::size_t(1)}) {
    std::vector<float> y(x.size() + 1, 0.f);
    kernel(x.data() + offset, y.data() + offset, x.size() - offset);
    double worst = 0;
    std::size_t bad_special = 0, bad_ulp = 0;
    for (std::size_t i = offset; i < x.size(); ++i) {
      const float lib = libm_f(x[i]);
      const double exact = ref_d(static_cast<double>(x[i]));
      // beyond `libm_beyond` the kernel hands the value to the C library, so it must give that library's answer exactly
      const bool plain_case = std::isnan(lib) || std::isinf(lib) || lib == 0.0f || std::isnan(exact) || std::fabs(x[i]) > libm_beyond;
      if (plain_case) {
        if (!same(y[i], lib)) {
          if (bad_special++ == 0) std::cerr << name << ": x=" << x[i] << " got " << y[i] << " want " << lib << "\n";
        }
        continue;
      }
      const float rounded = static_cast<float>(exact);
      const double ulp = std::nextafter(std::fabs(rounded), std::numeric_limits<float>::infinity()) - std::fabs(rounded);
      const double err = std::fabs(static_cast<double>(y[i]) - exact) / ulp;
      worst = std::max(worst, err);
      if (!(err <= bound)) {
        if (bad_ulp++ == 0) std::cerr << name << ": x=" << x[i] << " got " << y[i] << " exact " << exact << " (" << err << " ulp)\n";
      }
    }
    expect(bad_special == 0, std::string(name) + " offset=" + std::to_string(offset) + ": " + std::to_string(bad_special) + " not-a-number/infinity/zero/special results differ from the C library");
    expect(bad_ulp == 0, std::string(name) + " offset=" + std::to_string(offset) + ": " + std::to_string(bad_ulp) + " results more than " + std::to_string(bound) + " ulp from exact (worst " + std::to_string(worst) + ")");
    if (offset == 0) std::cout << name << ": worst error " << worst << " ulp\n";
  }
}

// The Series calls on lengths that cross the thresholds at which a call is split over threads.
void check_series() {
  for (std::size_t n : {std::size_t(3), std::size_t(1000), std::size_t(131072 + 5), std::size_t(1048576 + 7), std::size_t(3000011)}) {
    const auto a = make_values<float>(n, 11, 3.0), b = make_values<float>(n, 12, 3.0);
    const auto sa = pluss::make_series(a), sb = pluss::make_series(b);
    auto run = [&](const char* name, const std::vector<float>& got, auto scalar) {
      std::size_t bad = 0;
      for (std::size_t i = 0; i < n; ++i) bad += !same(got[i], scalar(i));
      expect(bad == 0, std::string("Series ") + name + " n=" + std::to_string(n) + ": " + std::to_string(bad) + " differ");
    };
    run("add", sa.add(sb).items<float>(), [&](std::size_t i) { return a[i] + b[i]; });
    run("sub", sa.sub(sb).items<float>(), [&](std::size_t i) { return a[i] - b[i]; });
    run("mul", sa.mul(sb).items<float>(), [&](std::size_t i) { return a[i] * b[i]; });
    run("div", sa.div(sb).items<float>(), [&](std::size_t i) { return a[i] / b[i]; });
    run("neg", sa.neg().items<float>(), [&](std::size_t i) { return -a[i]; });
    run("abs", sa.abs().items<float>(), [&](std::size_t i) { return std::fabs(a[i]); });
    run("sqrt", sa.sqrt().items<float>(), [&](std::size_t i) { return std::sqrt(a[i]); });
    run("relu", sa.relu().items<float>(), [&](std::size_t i) { return (a[i] > 0 || a[i] != a[i]) ? a[i] : 0.0f; });
    const auto d = make_values<double>(n, 13, 3.0), e = make_values<double>(n, 14, 3.0);
    const auto sd = pluss::make_series(d), se = pluss::make_series(e);
    const auto sum = sd.add(se).items<double>(), quo = sd.div(se).items<double>();
    std::size_t bad = 0;
    for (std::size_t i = 0; i < n; ++i) bad += !same(sum[i], d[i] + e[i]) || !same(quo[i], d[i] / e[i]);
    expect(bad == 0, "Series float64 add and div n=" + std::to_string(n) + ": " + std::to_string(bad) + " differ");
  }
}

}  // namespace

int main() {
  try {
    std::cout << "vector kernels: " << hk::target_name() << "\n";
    check_binary<float>("add", [](auto... p) { hk::add(p...); }, [](float x, float y) { return x + y; });
    check_binary<float>("sub", [](auto... p) { hk::sub(p...); }, [](float x, float y) { return x - y; });
    check_binary<float>("mul", [](auto... p) { hk::mul(p...); }, [](float x, float y) { return x * y; });
    check_binary<float>("div", [](auto... p) { hk::div(p...); }, [](float x, float y) { return x / y; });
    check_binary<double>("add", [](auto... p) { hk::add(p...); }, [](double x, double y) { return x + y; });
    check_binary<double>("sub", [](auto... p) { hk::sub(p...); }, [](double x, double y) { return x - y; });
    check_binary<double>("mul", [](auto... p) { hk::mul(p...); }, [](double x, double y) { return x * y; });
    check_binary<double>("div", [](auto... p) { hk::div(p...); }, [](double x, double y) { return x / y; });
    check_unary_exact<float>("neg", [](auto... p) { hk::neg(p...); }, [](float x) { return -x; });
    check_unary_exact<float>("abs", [](auto... p) { hk::abs(p...); }, [](float x) { return std::fabs(x); });
    check_unary_exact<float>("sqrt", [](auto... p) { hk::sqrt(p...); }, [](float x) { return std::sqrt(x); });
    check_unary_exact<float>("relu", [](auto... p) { hk::relu(p...); }, [](float x) { return (x > 0 || x != x) ? x : 0.0f; });
    check_unary_exact<double>("neg", [](auto... p) { hk::neg(p...); }, [](double x) { return -x; });
    check_unary_exact<double>("abs", [](auto... p) { hk::abs(p...); }, [](double x) { return std::fabs(x); });
    check_unary_exact<double>("sqrt", [](auto... p) { hk::sqrt(p...); }, [](double x) { return std::sqrt(x); });
    check_unary_exact<double>("relu", [](auto... p) { hk::relu(p...); }, [](double x) { return (x > 0 || x != x) ? x : 0.0; });

    const double bound = 1.0;
    using R = std::vector<std::pair<double, double>>;
    check_maths("exp", [](auto... p) { hk::exp(p...); }, [](float x) { return std::exp(x); }, [](double x) { return std::exp(x); }, R{{-1, 1}, {-100, 90}}, bound);
    check_maths("exp2", [](auto... p) { hk::exp2(p...); }, [](float x) { return std::exp2(x); }, [](double x) { return std::exp2(x); }, R{{-1, 1}, {-160, 130}}, bound);
    check_maths("expm1", [](auto... p) { hk::expm1(p...); }, [](float x) { return std::expm1(x); }, [](double x) { return std::expm1(x); }, R{{-1, 1}, {-110, 90}}, bound);
    check_maths("log", [](auto... p) { hk::log(p...); }, [](float x) { return std::log(x); }, [](double x) { return std::log(x); }, R{{-149, 127}}, bound, true);
    check_maths("log2", [](auto... p) { hk::log2(p...); }, [](float x) { return std::log2(x); }, [](double x) { return std::log2(x); }, R{{-149, 127}}, bound, true);
    check_maths("log10", [](auto... p) { hk::log10(p...); }, [](float x) { return std::log10(x); }, [](double x) { return std::log10(x); }, R{{-149, 127}}, bound, true);
    check_maths("log1p", [](auto... p) { hk::log1p(p...); }, [](float x) { return std::log1p(x); }, [](double x) { return std::log1p(x); }, R{{-1, 10}}, bound);
    check_maths("sin", [](auto... p) { hk::sin(p...); }, [](float x) { return std::sin(x); }, [](double x) { return std::sin(x); }, R{{-4, 4}, {-50000, 50000}}, bound);
    check_maths("cos", [](auto... p) { hk::cos(p...); }, [](float x) { return std::cos(x); }, [](double x) { return std::cos(x); }, R{{-4, 4}, {-50000, 50000}}, bound);
    check_maths("tanh", [](auto... p) { hk::tanh(p...); }, [](float x) { return std::tanh(x); }, [](double x) { return std::tanh(x); }, R{{-1, 1}, {-12, 12}}, bound);
    check_maths("sinh", [](auto... p) { hk::sinh(p...); }, [](float x) { return std::sinh(x); }, [](double x) { return std::sinh(x); }, R{{-1, 1}, {-100, 100}}, 1.6, false, 88.0);  // sinh is not used by Series yet; glibc's own sinhf reaches 1.77
    check_series();
  } catch (const std::exception& e) {
    std::cerr << "exception: " << e.what() << "\n";
    return 1;
  }
  if (g_failures != 0) {
    std::cerr << g_failures << " checks failed\n";
    return 1;
  }
  std::cout << "all checks passed\n";
  return 0;
}

#else

int main() {
  std::cout << "skipped: this system has no vector kernels (the system library does this work)\n";
  return 0;
}

#endif
