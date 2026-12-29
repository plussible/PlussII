// Writes, for each Highway maths function and region of inputs, the inputs, the Highway outputs and the C library outputs as
// raw binary files, so hwy_accuracy.py can measure the error in ULPs (units in the last place) against a high-precision
// reference. It decides which Series kernels may use Highway: accuracy comes first.
//
// Build:  clang++ -O3 -std=c++17 -DPLUSS_HAS_HWY=1 -I <highway> -I PlussQit/benchmarks PlussQit/benchmarks/hwy_accuracy.cpp
//           <highway>/hwy/{abort,per_target,print,targets,timer,aligned_allocator}.cc -o hwy_accuracy
// Usage:  hwy_accuracy <output folder>
// Files:  <fn>_<dtype>_<region>.{x,h,l,s}.bin  (inputs, raw Highway, libm, shipped kernel)  and  index.txt  ("<fn> <dtype> <region> <count>")
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include "CodeM/native/cpu/HwyKernels.h"

#undef HWY_TARGET_INCLUDE
#define HWY_TARGET_INCLUDE "hwy_accuracy.cpp"
#include "hwy/foreach_target.h"  // must come before highway.h
#include "hwy/highway.h"
#include "hwy/contrib/math/math-inl.h"

HWY_BEFORE_NAMESPACE();
namespace hwy_acc {
namespace HWY_NAMESPACE {
namespace hn = hwy::HWY_NAMESPACE;

template <class T>
void Run(int fn, const T* HWY_RESTRICT x, T* HWY_RESTRICT y, size_t n) {
  const hn::ScalableTag<T> d;
  const hn::CappedTag<T, 1> d1;
  const size_t lanes = hn::Lanes(d);
  auto apply = [&](auto dd, auto v) HWY_ATTR {
    switch (fn) {
      case 0: return hn::Exp(dd, v);
      case 1: return hn::Exp2(dd, v);
      case 2: return hn::Expm1(dd, v);
      case 3: return hn::Log(dd, v);
      case 4: return hn::Log2(dd, v);
      case 5: return hn::Log10(dd, v);
      case 6: return hn::Log1p(dd, v);
      case 7: return hn::Sin(dd, v);
      case 8: return hn::Cos(dd, v);
      case 9: return hn::Tanh(dd, v);
      default: return hn::Sinh(dd, v);
    }
  };
  size_t i = 0;
  for (; i + lanes <= n; i += lanes) hn::StoreU(apply(d, hn::LoadU(d, x + i)), d, y + i);
  for (; i < n; ++i) hn::StoreU(apply(d1, hn::LoadU(d1, x + i)), d1, y + i);
}
void RunF32(int fn, const float* x, float* y, size_t n) { Run<float>(fn, x, y, n); }
void RunF64(int fn, const double* x, double* y, size_t n) { Run<double>(fn, x, y, n); }
const char* TargetOf() { return hwy::TargetName(HWY_TARGET); }

}  // namespace HWY_NAMESPACE
}  // namespace hwy_acc
HWY_AFTER_NAMESPACE();

#if HWY_ONCE
namespace hwy_acc {
HWY_EXPORT(RunF32);
HWY_EXPORT(RunF64);
HWY_EXPORT(TargetOf);
}  // namespace hwy_acc

namespace {

enum Fn { kExp, kExp2, kExpm1, kLog, kLog2, kLog10, kLog1p, kSin, kCos, kTanh, kSinh, kFnCount };
static const char* const kFnName[] = {"exp", "exp2", "expm1", "log", "log2", "log10", "log1p", "sin", "cos", "tanh", "sinh"};

template <class T> T libm(int fn, T x) {
  switch (fn) {
    case 0: return std::exp(x);
    case 1: return std::exp2(x);
    case 2: return std::expm1(x);
    case 3: return std::log(x);
    case 4: return std::log2(x);
    case 5: return std::log10(x);
    case 6: return std::log1p(x);
    case 7: return std::sin(x);
    case 8: return std::cos(x);
    case 9: return std::tanh(x);
    default: return std::sinh(x);
  }
}

struct Region { std::string name; std::vector<double> x; };

std::mt19937_64 rng(12345);
std::vector<double> uniform(double lo, double hi, size_t n) {
  std::uniform_real_distribution<double> u(lo, hi);
  std::vector<double> v(n);
  for (auto& e : v) e = u(rng);
  return v;
}
// Signed values whose magnitude is spread evenly over the exponents lo2..hi2 (as powers of two).
std::vector<double> logmag(double lo2, double hi2, size_t n, bool both_signs) {
  std::uniform_real_distribution<double> u(lo2, hi2), s(0, 1);
  std::vector<double> v(n);
  for (auto& e : v) { e = std::exp2(u(rng)); if (both_signs && s(rng) < 0.5) e = -e; }
  return v;
}
// Points next to multiples of pi (where sin or cos crosses zero), with the offset a few units of the last place of the input.
std::vector<double> near_pi_multiples(double half, size_t n, bool cos_zero) {
  std::uniform_int_distribution<long> k(1, (long)(39000.0 / 3.14159265358979 * 0.99));
  std::uniform_real_distribution<double> off(-1e-3, 1e-3);
  std::vector<double> v(n);
  for (auto& e : v) {
    const double base = (double)k(rng) * 3.14159265358979323846 + (cos_zero ? 1.57079632679489661923 : 0.0);
    e = (rng() & 1 ? 1 : -1) * (base + off(rng) * half);
  }
  return v;
}

std::vector<Region> regions(int fn, bool f64, size_t n) {
  std::vector<Region> r;
  const double lim_exp = f64 ? 709.0 : 88.0;
  const double lim_exp_low = f64 ? -745.0 : -103.0;
  switch (fn) {
    case kExp: case kExp2: case kExpm1: case kSinh: case kTanh: {
      const double s = (fn == kExp2) ? 1.4426950408889634 : 1.0;  // exp2 domain is the exp domain scaled
      const double hi = fn == kSinh ? (f64 ? 709.0 : 88.5) : (fn == kTanh ? 25.0 : lim_exp * s);
      r.push_back({"unit", uniform(-1, 1, n)});
      r.push_back({"typical", uniform(-6, 6, n)});
      r.push_back({"wide", uniform(-hi, hi, n)});
      r.push_back({"tiny", logmag(-60, -10, n, true)});
      if (fn == kExp || fn == kExp2) {
        r.push_back({"underflow", uniform(lim_exp_low * s, -(f64 ? 700.0 : 86.0) * s, n)});
        r.push_back({"overflow_edge", uniform((f64 ? 706.0 : 87.0) * s, (f64 ? 711.0 : 90.0) * s, n)});
      }
      break;
    }
    case kLog: case kLog2: case kLog10: case kLog1p: {
      if (fn == kLog1p) {
        r.push_back({"unit", uniform(-0.99, 4, n)});
        r.push_back({"tiny", logmag(-60, -10, n, true)});
        r.push_back({"wide", logmag(0, f64 ? 1000 : 120, n, false)});
        std::vector<double> nm1(n);
        std::uniform_int_distribution<long> k(1, 1L << 20);
        for (auto& e : nm1) e = -1.0 + (double)k(rng) * std::ldexp(1.0, -24);  // the floats just above -1
        r.push_back({"near_minus_one", nm1});
      } else {
        r.push_back({"unit", uniform(1e-3, 10, n)});
        r.push_back({"wide", logmag(f64 ? -1020 : -120, f64 ? 1020 : 120, n, false)});
        std::vector<double> near1 = uniform(-1e-3, 1e-3, n);
        for (auto& e : near1) e += 1.0;
        r.push_back({"near_one", near1});
        r.push_back({"subnormal", logmag(f64 ? -1073 : -148, f64 ? -1023 : -127, n, false)});
      }
      break;
    }
    case kSin: case kCos: {
      r.push_back({"unit", uniform(-3.2, 3.2, n)});
      r.push_back({"typical", uniform(-100, 100, n)});
      r.push_back({"wide", uniform(-39000, 39000, n)});
      r.push_back({"near_zeros", near_pi_multiples(1.0, n, fn == kCos)});
      r.push_back({"tiny", logmag(-60, -10, n, true)});
      r.push_back({"beyond_39000", logmag(15.3, 33, n, true)});  // 40,000 up to about 8.6e9
      break;
    }
  }
  return r;
}

std::vector<double> specials(int fn) {
  const double inf = std::numeric_limits<double>::infinity();
  std::vector<double> v = {0.0, -0.0, 1.0, -1.0, inf, -inf, std::nan(""), 0.5, 2.0, 1e-30, -1e-30, 1e30, -1e30,
                           (double)FLT_MAX, -(double)FLT_MAX, (double)FLT_MIN, (double)FLT_TRUE_MIN, -(double)FLT_TRUE_MIN, 88.7, -88.7, 89.0, -104.0, -110.0};
  if (fn == kLog || fn == kLog2 || fn == kLog10 || fn == kLog1p) { v.push_back(-1.0); v.push_back(-2.0); }
  return v;
}

template <class T>
void write(const std::string& dir, const std::string& stem, const std::vector<T>& x, const std::vector<T>& h, const std::vector<T>& l, const std::vector<T>& s) {
  auto put = [&](const char* ext, const std::vector<T>& a) {
    FILE* f = std::fopen((dir + "/" + stem + "." + ext + ".bin").c_str(), "wb");
    std::fwrite(a.data(), sizeof(T), a.size(), f);
    std::fclose(f);
  };
  put("x", x); put("h", h); put("l", l); put("s", s);
}

template <class T>
void run(int fn, const std::string& dir, FILE* index, const std::string& region, const std::vector<double>& xd) {
  std::vector<T> x(xd.size()), h(xd.size()), l(xd.size());
  for (size_t i = 0; i < xd.size(); ++i) x[i] = static_cast<T>(xd[i]);
  if constexpr (sizeof(T) == 4) HWY_DYNAMIC_DISPATCH(hwy_acc::RunF32)(fn, x.data(), h.data(), x.size());
  else HWY_DYNAMIC_DISPATCH(hwy_acc::RunF64)(fn, x.data(), h.data(), x.size());
  for (size_t i = 0; i < x.size(); ++i) l[i] = libm<T>(fn, x[i]);
  // The shipped kernel: float32 only; float64 has none, so its column repeats the C library.
  std::vector<T> sh = l;
  if constexpr (sizeof(T) == 4) {
    namespace hk = pluss::codem::native::cpu::hwy_kernels;
    using Ptr = void (*)(const float*, float*, std::size_t);
    static const Ptr table[] = {hk::exp, hk::exp2, hk::expm1, hk::log, hk::log2, hk::log10, hk::log1p, hk::sin, hk::cos, hk::tanh, hk::sinh};
    table[fn](x.data(), sh.data(), x.size());
  }
  const char* dt = sizeof(T) == 4 ? "f32" : "f64";
  const std::string stem = std::string(kFnName[fn]) + "_" + dt + "_" + region;
  write(dir, stem, x, h, l, sh);
  std::fprintf(index, "%s %s %s %zu\n", kFnName[fn], dt, region.c_str(), x.size());
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) { std::fprintf(stderr, "usage: hwy_accuracy <output folder>\n"); return 2; }
  const std::string dir = argv[1];
  FILE* index = std::fopen((dir + "/index.txt").c_str(), "w");
  std::printf("target %s\n", HWY_DYNAMIC_DISPATCH(hwy_acc::TargetOf)());
  for (int fn = 0; fn < kFnCount; ++fn) {
    for (int f64 = 0; f64 < 2; ++f64) {
      const size_t n = f64 ? 20000 : 200000;
      for (auto& r : regions(fn, f64, n)) {
        if (f64) run<double>(fn, dir, index, r.name, r.x); else run<float>(fn, dir, index, r.name, r.x);
      }
      const auto sp = specials(fn);
      if (f64) run<double>(fn, dir, index, "special", sp); else run<float>(fn, dir, index, "special", sp);
    }
  }
  std::fclose(index);
  return 0;
}
#endif  // HWY_ONCE
