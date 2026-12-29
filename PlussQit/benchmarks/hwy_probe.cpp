// Standalone probe: plain loops against Highway loops for add, relu, exp and sin, on float32 and float64.
// It does not touch pluss::Series. It answers one question: how much does a run-time-selected vector path (and a vector
// exp/sin) gain over the plain loops that Series uses on Linux and Windows, on the machine it runs on.
//
// Build (one command; Highway's sources and the shipped kernels are compiled in):
//   clang++ -O3 -std=c++17 -DPLUSS_HAS_HWY=1 -I <highway> -I PlussQit/benchmarks -I PlussQit/src PlussQit/benchmarks/hwy_probe.cpp PlussQit/src/CodeM/native/cpu/HwyKernels.cpp <highway>/hwy/{abort,per_target,print,targets,timer,aligned_allocator}.cc -o hwy_probe
// Usage: hwy_probe [--quick]
// Output: one JSON object per line, {"lib":"plain"|"hwy"|"hwy_mt"|"plain_mt","op":...,"dtype":...,"n":...,"ms":...}, plus
// {"info":...} lines with the target the run-time choice picked and the largest relative error of the vector exp and sin.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "CodeM/native/cpu/HwyKernels.h"

#undef HWY_TARGET_INCLUDE
#define HWY_TARGET_INCLUDE "hwy_probe.cpp"
#include "hwy/foreach_target.h"  // must come before highway.h
#include "hwy/highway.h"
#include "hwy/contrib/math/math-inl.h"

HWY_BEFORE_NAMESPACE();
namespace hwy_probe {
namespace HWY_NAMESPACE {
namespace hn = hwy::HWY_NAMESPACE;

template <class T, class Op>
void Binary(const T* HWY_RESTRICT a, const T* HWY_RESTRICT b, T* HWY_RESTRICT o, size_t n, Op op) {
  const hn::ScalableTag<T> d;
  const size_t lanes = hn::Lanes(d);
  size_t i = 0;
  for (; i + lanes <= n; i += lanes) hn::StoreU(op(d, hn::LoadU(d, a + i), hn::LoadU(d, b + i)), d, o + i);
  for (; i < n; ++i) {
    const auto va = hn::LoadU(hn::CappedTag<T, 1>(), a + i);
    const auto vb = hn::LoadU(hn::CappedTag<T, 1>(), b + i);
    hn::StoreU(op(hn::CappedTag<T, 1>(), va, vb), hn::CappedTag<T, 1>(), o + i);
  }
}

template <class T, class Op>
void Unary(const T* HWY_RESTRICT a, T* HWY_RESTRICT o, size_t n, Op op) {
  const hn::ScalableTag<T> d;
  const size_t lanes = hn::Lanes(d);
  size_t i = 0;
  for (; i + lanes <= n; i += lanes) hn::StoreU(op(d, hn::LoadU(d, a + i)), d, o + i);
  for (; i < n; ++i) {
    const hn::CappedTag<T, 1> d1;
    hn::StoreU(op(d1, hn::LoadU(d1, a + i)), d1, o + i);
  }
}

struct AddOp { template <class D, class V> V operator()(D, V x, V y) const { return hn::Add(x, y); } };
// NaN passes through, as in the Series relu.
struct ReluOp { template <class D, class V> V operator()(D d, V x) const { return hn::IfThenElse(hn::Or(hn::Gt(x, hn::Zero(d)), hn::Ne(x, x)), x, hn::Zero(d)); } };
struct ExpOp { template <class D, class V> V operator()(D d, V x) const { return hn::Exp(d, x); } };
struct SinOp { template <class D, class V> V operator()(D d, V x) const { return hn::Sin(d, x); } };

void AddF32(const float* a, const float* b, float* o, size_t n) { Binary(a, b, o, n, AddOp()); }
void AddF64(const double* a, const double* b, double* o, size_t n) { Binary(a, b, o, n, AddOp()); }
void ReluF32(const float* a, float* o, size_t n) { Unary(a, o, n, ReluOp()); }
void ExpF32(const float* a, float* o, size_t n) { Unary(a, o, n, ExpOp()); }
void ExpF64(const double* a, double* o, size_t n) { Unary(a, o, n, ExpOp()); }
void SinF32(const float* a, float* o, size_t n) { Unary(a, o, n, SinOp()); }
void SinF64(const double* a, double* o, size_t n) { Unary(a, o, n, SinOp()); }
const char* TargetOf() { return hwy::TargetName(HWY_TARGET); }
size_t LanesF32() { return hn::Lanes(hn::ScalableTag<float>()); }

}  // namespace HWY_NAMESPACE
}  // namespace hwy_probe
HWY_AFTER_NAMESPACE();

#if HWY_ONCE
namespace hwy_probe {
HWY_EXPORT(AddF32);
HWY_EXPORT(AddF64);
HWY_EXPORT(ReluF32);
HWY_EXPORT(ExpF32);
HWY_EXPORT(ExpF64);
HWY_EXPORT(SinF32);
HWY_EXPORT(SinF64);
HWY_EXPORT(TargetOf);
HWY_EXPORT(LanesF32);
}  // namespace hwy_probe

namespace {

volatile double sink = 0.0;

double median_ms(int reps, const std::function<void()>& fn) {
  fn();
  fn();
  std::vector<double> t;
  for (int i = 0; i < reps; ++i) {
    const auto t0 = std::chrono::steady_clock::now();
    fn();
    t.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
  }
  std::sort(t.begin(), t.end());
  return t[t.size() / 2];
}

void emit(const char* lib, const char* op, const char* dtype, std::int64_t n, int reps, const std::function<void()>& fn) {
  std::printf("{\"lib\":\"%s\",\"op\":\"%s\",\"dtype\":\"%s\",\"n\":%lld,\"ms\":%.6f,\"reps\":%d}\n", lib, op, dtype,
              (long long)n, median_ms(reps, fn), reps);
  std::fflush(stdout);
}

// Split [0, n) over the hardware threads, a thread per block, joined before returning. The pool in Series does the same
// work with persistent workers; spawning here costs about 50 microseconds, which the 1M and 10M sizes can carry.
void parallel(std::int64_t n, const std::function<void(std::int64_t, std::int64_t)>& fn) {
  const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
  if (hw == 1 || n < 1000000) { fn(0, n); return; }
  std::vector<std::thread> th;
  const std::int64_t blk = (n + hw - 1) / hw;
  for (unsigned k = 1; k < hw; ++k) {
    const std::int64_t b0 = k * blk, b1 = std::min<std::int64_t>(n, b0 + blk);
    if (b0 < b1) th.emplace_back(fn, b0, b1);
  }
  fn(0, std::min<std::int64_t>(n, blk));
  for (auto& t : th) t.join();
}

template <class T> T fill_value(std::mt19937& g, bool wide) {
  std::normal_distribution<double> nd(0.0, wide ? 3.0 : 1.0);
  return static_cast<T>(nd(g));
}

template <class T>
void run_dtype(const char* dtype, std::int64_t n, bool quick,
               void (*hadd)(const T*, const T*, T*, size_t), void (*hrelu)(const T*, T*, size_t),
               void (*hexp)(const T*, T*, size_t), void (*hsin)(const T*, T*, size_t)) {
  std::mt19937 g(1);
  std::vector<T> a(n), b(n), o(n);
  for (std::int64_t i = 0; i < n; ++i) { a[i] = fill_value<T>(g, false); b[i] = fill_value<T>(g, false); }
  const int reps = quick ? 5 : (n <= 100000 ? 200 : 20);
  const T* ap = a.data(); const T* bp = b.data(); T* op = o.data();
  auto touch = [&] { sink = sink + static_cast<double>(op[n / 2]); };
  const bool mt = n >= 1000000;

  // Plain loops: the same shape as the Series kernels (clang loop pragmas, std::exp and std::sin per element).
  emit("plain", "add", dtype, n, reps, [&] {
#pragma clang loop vectorize(enable) interleave(enable)
    for (std::int64_t i = 0; i < n; ++i) op[i] = ap[i] + bp[i];
    touch(); });
  if (hrelu) emit("plain", "relu", dtype, n, reps, [&] {
#pragma clang loop vectorize(enable) interleave(enable)
    for (std::int64_t i = 0; i < n; ++i) { const T x = ap[i]; op[i] = (x > T(0) || x != x) ? x : T(0); }
    touch(); });
  emit("plain", "exp", dtype, n, reps, [&] { for (std::int64_t i = 0; i < n; ++i) op[i] = std::exp(ap[i]); touch(); });
  emit("plain", "sin", dtype, n, reps, [&] { for (std::int64_t i = 0; i < n; ++i) op[i] = std::sin(ap[i]); touch(); });

  emit("hwy", "add", dtype, n, reps, [&] { hadd(ap, bp, op, n); touch(); });
  if (hrelu) emit("hwy", "relu", dtype, n, reps, [&] { hrelu(ap, op, n); touch(); });
  emit("hwy", "exp", dtype, n, reps, [&] { hexp(ap, op, n); touch(); });
  emit("hwy", "sin", dtype, n, reps, [&] { hsin(ap, op, n); touch(); });

  if (mt) {
    emit("plain_mt", "add", dtype, n, reps, [&] { parallel(n, [&](std::int64_t b0, std::int64_t b1) { for (std::int64_t i = b0; i < b1; ++i) op[i] = ap[i] + bp[i]; }); touch(); });
    emit("plain_mt", "exp", dtype, n, reps, [&] { parallel(n, [&](std::int64_t b0, std::int64_t b1) { for (std::int64_t i = b0; i < b1; ++i) op[i] = std::exp(ap[i]); }); touch(); });
    emit("plain_mt", "sin", dtype, n, reps, [&] { parallel(n, [&](std::int64_t b0, std::int64_t b1) { for (std::int64_t i = b0; i < b1; ++i) op[i] = std::sin(ap[i]); }); touch(); });
    emit("hwy_mt", "add", dtype, n, reps, [&] { parallel(n, [&](std::int64_t b0, std::int64_t b1) { hadd(ap + b0, bp + b0, op + b0, b1 - b0); }); touch(); });
    emit("hwy_mt", "exp", dtype, n, reps, [&] { parallel(n, [&](std::int64_t b0, std::int64_t b1) { hexp(ap + b0, op + b0, b1 - b0); }); touch(); });
    emit("hwy_mt", "sin", dtype, n, reps, [&] { parallel(n, [&](std::int64_t b0, std::int64_t b1) { hsin(ap + b0, op + b0, b1 - b0); }); touch(); });
  }
}


// The shipped kernels (float32 maths computed in float64 and rounded once), on one thread and split over the cores.
void run_ship(std::int64_t n, bool quick) {
  namespace hk = pluss::codem::native::cpu::hwy_kernels;
  std::mt19937 g(1);
  std::vector<float> a(n), b(n), o(n);
  for (std::int64_t i = 0; i < n; ++i) { a[i] = fill_value<float>(g, false); b[i] = fill_value<float>(g, false); }
  std::vector<float> pos(n);
  for (std::int64_t i = 0; i < n; ++i) pos[i] = std::fabs(a[i]) + 0.01f;
  const int reps = quick ? 5 : (n <= 100000 ? 200 : 20);
  const float* ap = a.data(); const float* bp = b.data(); const float* pp = pos.data(); float* op = o.data();
  auto touch = [&] { sink = sink + static_cast<double>(op[n / 2]); };
  using U = void (*)(const float*, float*, std::size_t);
  const std::pair<const char*, U> unary[] = {{"exp", hk::exp}, {"sin", hk::sin}, {"relu", hk::relu}, {"log", hk::log}, {"tanh", hk::tanh}, {"cos", hk::cos}};
  emit("ship", "add", "float32", n, reps, [&] { hk::add(ap, bp, op, n); touch(); });
  for (auto& [name, fn] : unary) {
    const float* in = std::string(name) == "log" ? pp : ap;
    emit("ship", name, "float32", n, reps, [&] { fn(in, op, n); touch(); });
  }
  if (n >= 1000000) {
    emit("ship_mt", "add", "float32", n, reps, [&] { parallel(n, [&](std::int64_t b0, std::int64_t b1) { hk::add(ap + b0, bp + b0, op + b0, b1 - b0); }); touch(); });
    for (auto& [name, fn] : unary) {
      const float* in = std::string(name) == "log" ? pp : ap;
      emit("ship_mt", name, "float32", n, reps, [&] { parallel(n, [&](std::int64_t b0, std::int64_t b1) { fn(in + b0, op + b0, b1 - b0); }); touch(); });
    }
  }
}

// Largest relative error of the vector exp and sin against the double-precision library, over inputs the benchmarks use.
void accuracy() {
  std::mt19937 g(7);
  const std::int64_t n = 200000;
  std::vector<float> x(n), y(n);
  for (auto& v : x) v = fill_value<float>(g, true);
  double worst_exp = 0, worst_sin = 0;
  HWY_DYNAMIC_DISPATCH(hwy_probe::ExpF32)(x.data(), y.data(), n);
  for (std::int64_t i = 0; i < n; ++i) { const double r = std::exp((double)x[i]); if (std::isfinite(r) && r > 0) worst_exp = std::max(worst_exp, std::fabs(y[i] - r) / r); }
  HWY_DYNAMIC_DISPATCH(hwy_probe::SinF32)(x.data(), y.data(), n);
  for (std::int64_t i = 0; i < n; ++i) { const double r = std::sin((double)x[i]); if (std::fabs(r) > 1e-6) worst_sin = std::max(worst_sin, std::fabs(y[i] - r) / std::fabs(r)); }
  std::printf("{\"info\":\"accuracy_f32\",\"max_rel_err_exp\":%.3e,\"max_rel_err_sin\":%.3e,\"float_eps\":%.3e}\n", worst_exp, worst_sin, (double)1.1920929e-07);
  std::vector<double> xd(n), yd(n);
  for (std::int64_t i = 0; i < n; ++i) xd[i] = x[i];
  double we = 0, ws = 0;
  HWY_DYNAMIC_DISPATCH(hwy_probe::ExpF64)(xd.data(), yd.data(), n);
  for (std::int64_t i = 0; i < n; ++i) { const double r = std::exp(xd[i]); if (std::isfinite(r) && r > 0) we = std::max(we, std::fabs(yd[i] - r) / r); }
  HWY_DYNAMIC_DISPATCH(hwy_probe::SinF64)(xd.data(), yd.data(), n);
  for (std::int64_t i = 0; i < n; ++i) { const double r = std::sin(xd[i]); if (std::fabs(r) > 1e-6) ws = std::max(ws, std::fabs(yd[i] - r) / std::fabs(r)); }
  std::printf("{\"info\":\"accuracy_f64\",\"max_rel_err_exp\":%.3e,\"max_rel_err_sin\":%.3e,\"double_eps\":%.3e}\n", we, ws, 2.220446e-16);
}

}  // namespace

int main(int argc, char** argv) {
  const bool quick = argc > 1 && std::string(argv[1]) == "--quick";
  std::printf("{\"info\":\"target\",\"chosen\":\"%s\",\"f32_lanes\":%zu,\"threads\":%u}\n",
              HWY_DYNAMIC_DISPATCH(hwy_probe::TargetOf)(), HWY_DYNAMIC_DISPATCH(hwy_probe::LanesF32)(),
              std::thread::hardware_concurrency());
  accuracy();
  const std::vector<std::int64_t> sizes = quick ? std::vector<std::int64_t>{100000, 1000000} : std::vector<std::int64_t>{100000, 1000000, 10000000};
  for (auto n : sizes) {
    run_dtype<float>("float32", n, quick, HWY_DYNAMIC_DISPATCH(hwy_probe::AddF32), HWY_DYNAMIC_DISPATCH(hwy_probe::ReluF32),
                     HWY_DYNAMIC_DISPATCH(hwy_probe::ExpF32), HWY_DYNAMIC_DISPATCH(hwy_probe::SinF32));
    run_ship(n, quick);
    run_dtype<double>("float64", n, quick, HWY_DYNAMIC_DISPATCH(hwy_probe::AddF64), nullptr,
                      HWY_DYNAMIC_DISPATCH(hwy_probe::ExpF64), HWY_DYNAMIC_DISPATCH(hwy_probe::SinF64));
  }
  return 0;
}
#endif  // HWY_ONCE
