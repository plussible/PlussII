#include <pluss/pluss.h>
#include <pluss/codem/cpu_diagnostics.h>
#include "MSharp/CpuBudget.h"
#include "CodeM/native/cpu/BlasGemm.h"
#include <cfenv>
#include "CodeM/native/cpu/CpuDispatch.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace d = pluss::codem::native::cpu::dispatch;
namespace {
void check(bool ok, const char* reason) {
  if (!ok) throw std::runtime_error(reason);
}

void policy_tests() {
  constexpr unsigned avx = 7u << 26;
  constexpr unsigned both = (1u << 5) | (1u << 16);
  for (unsigned bit : {26, 27, 28})
    check(!d::decode_x86(avx ^ (1u << bit), both, 0xe6).avx2, "missing AVX prerequisite");
  for (unsigned state : {0u, 2u, 4u})
    check(!d::decode_x86(avx, both, state).avx2, "missing XMM/YMM state");
  for (unsigned state : {6u, 0x66u, 0xa6u, 0xc6u}) {
    const auto f = d::decode_x86(avx, both, state);
    check(f.avx2 && !f.avx512f, "missing AVX-512 state");
  }
  check(!d::decode_x86(avx, 0, 0xe6).avx2, "absent AVX2");
  check(!d::decode_x86(avx, 1u << 5, 0xe6).avx512f, "absent AVX-512F");
  const auto x86 = d::decode_x86(avx, both, 0xe6);
  check(x86.avx2 && x86.avx512f, "full register state");
  constexpr auto bw=1u<<30;
  check(!x86.avx512bw && d::decode_x86(avx,both|bw,0xe6).avx512bw,"AVX-512BW bit");
  check(!d::decode_x86(avx,(1u<<5)|bw,0xe6).avx512bw,"BW without foundation");
  check(!d::decode_x86(avx,both|bw,0x66).avx512bw,"BW without OS state");
  using R = d::Route;
  d::Variants v{x86, false};
  check(d::select(x86, v, "").route == R::Avx512, "full x86 selection");
  check(d::select(x86, v, "avx2").route == R::Avx2, "narrower route");
  v.built.avx512f = false;
  check(d::select(x86, v, "auto").route == R::Avx2, "uncompiled variant");
  check(d::select(x86, v, "avx512").rejected, "uncompiled forced variant");
  check(d::select({}, v, "avx2").rejected, "unsupported forced variant");
  check(d::select({}, v, "").route == R::Baseline, "baseline CPU");
  v = {{true}, true};
  check(d::select({true}, v, "auto").route == R::Accelerate, "Apple default");
  check(d::select({true}, v, "neon").route == R::Neon, "NEON selection");
  check(d::select({true}, v, "baseline").route == R::Baseline, "baseline override");
  check(d::select({true}, v, "unknown").rejected, "unknown override");
}

template<class T>
void spans(d::SpanOps<T> ops) {
  using L = std::numeric_limits<T>;
  const T inf = L::infinity();
  const T values[] = {0, -T(0), T(1.25), -T(7.5), inf, -inf, L::quiet_NaN(),
                      L::min(), L::denorm_min(), L::max(), T(2), T(-1)};
  for (int n = 0; n <= 67; ++n) {
    std::vector<T> a(n+1), b(n+2), result(n+2, T(19));
    for (int i = 0; i < n; ++i) {
      a[i+1] = values[i % 12];
      b[i+2] = values[(i+n) % 12];
    }
    // Dyadic inputs make the exact result independent of the lane order.
    std::vector<T> terms(n+1);
    T exact = 0;
    for (int i = 0; i < n; ++i) {
      terms[i+1] = T(i%17 - 7) / 64;
      exact += terms[i+1];
    }
    check(ops.sum_native(terms.data()+1, n) == exact, "native sum");
    for (auto fn : {ops.add, ops.mul, ops.sub, ops.div}) {
      fn(a.data()+1, b.data()+2, result.data()+1, n);
      auto in_place = a;
      fn(in_place.data()+1, b.data()+2, in_place.data()+1, n);
      check(result.front() == 19 && result.back() == 19, "tail overwrote guard");
      for (int i = 0; i < n; ++i) {
        const T x=a[i+1], y=b[i+2];
        T ref = fn==ops.add ? x+y : fn==ops.mul ? x*y : fn==ops.sub ? x-y : x/y;
        T got = result[i+1];
        check(std::isnan(ref) ? std::isnan(in_place[i+1]) : in_place[i+1] == ref, "in-place mismatch");
        check(std::isnan(ref) ? std::isnan(got) :
              got == ref && std::signbit(got) == std::signbit(ref), "span mismatch");
      }
    }
  }
}

template<class T>
void series_cases() {
  auto x = pluss::make_series(std::vector<T>{1,2,3,4,5,6}).reshape({2,3});
  auto row = pluss::make_series(std::vector<T>{2,3,4});
  check(x.add(row).sum().template item<double>() == 39, "broadcast");
  check(x.sub(row).template host<T>() == std::vector<T>({-1,-1,-1,2,2,2}), "row subtraction");
  check(row.div(x).template host<T>() == std::vector<T>({2,T(1.5),T(4)/3,T(0.5),T(3)/5,T(4)/6}), "reverse division");
  auto scalar = pluss::make_series(std::vector<T>{2});
  check(scalar.sub(x).template host<T>() == std::vector<T>({1,0,-1,-2,-3,-4}), "left scalar");
  check(x.div(scalar).template host<T>() == std::vector<T>({T(.5),1,T(1.5),2,T(2.5),3}), "right scalar");
  check(x.add(2.0).sub(1.0).mul(4.0).div(2.0).template host<T>() ==
        std::vector<T>({4,6,8,10,12,14}), "scalar literals");
  auto tracked = x.clone();
  tracked.tracks_slope_(true);
  tracked.mul(3.0).div(2.0).sum().reverse();
  check(tracked.sensitivity().template host<T>() == std::vector<T>(6,T(1.5)), "scalar gradient");
  auto mask = x.gt(row);
  check(pluss::series::where(mask,row,x).template host<T>() == std::vector<T>({1,2,3,2,3,4}), "row selection");
  auto row_mask = row.gt(2);
  check(pluss::series::where(row_mask,x,row).template host<T>() == std::vector<T>({2,2,3,2,5,6}), "row mask");
  auto view = x.transpose(0,1);
  check(view.mul(view).sum().template item<double>() == 91, "view");
  check(pluss::series::where(view.lt(4),view,view.neg()).template host<T>() ==
        std::vector<T>({1,-4,2,-5,3,-6}), "strided select");
  auto u = x.clone();
  u.tracks_slope_(true);
  u.sub(row).div(row).sum().reverse();
  auto grad = u.sensitivity().template host<T>();
  for (int i=0;i<6;++i) check(grad[i] == T(1)/T(i%3+2), "broadcast gradient");
  x.tracks_slope_(true);
  x.mul(x).add(x).sum().reverse();
  check(x.sensitivity().template host<T>() == std::vector<T>({3,5,7,9,11,13}), "gradient");
  for (int n : {1024, 100000, 1048579}) {
    std::vector<T> a(n), b(n);
    for (int i = 0; i < n; ++i) {
      a[i] = T(i%127-63) / 64;
      b[i] = T(i%51-24) / 32;
    }
    auto lhs = pluss::make_series(a), rhs = pluss::make_series(b);
    for (bool mul : {false, true}) {
      auto run = [&]{return mul ? lhs.mul(rhs) : lhs.add(rhs);};
      auto out = run().template host<T>();
      check(out.size() == a.size(), "shape");
      for (int i = 0; i < n; ++i)
        check(out[i] == (mul ? a[i]*b[i] : a[i]+b[i]), "Series result");
      std::array<double, 31> times;
      for (auto& us : times) {
        auto start = std::chrono::steady_clock::now();
        auto y = run();
        volatile auto first = *reinterpret_cast<const T*>(y.raw_data());
        (void)first;
        us = std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
      }
      std::sort(times.begin(), times.end());
      std::cout << (mul ? "mul " : "add ") << sizeof(T)*8 << ' ' << n << " median_us " << times[15] << '\n';
    }
  }
}
} // namespace

int main() {
  try {
    policy_tests();
    std::array<std::thread, 8> threads;
    std::array<const d::Arithmetic*, 8> tables{};
    std::atomic<bool> go{false};
    for (std::size_t i = 0; i < threads.size(); ++i)
      threads[i] = std::thread([&,i]{ while (!go.load()) std::this_thread::yield(); tables[i] = &d::arithmetic(); });
    go.store(true);
    for (auto& t : threads) t.join();
    const auto& table = d::arithmetic();
    for (auto* p : tables) check(p == &table, "cache initialization");
    const char* env = std::getenv("PLUSS_CPU_DISPATCH");
    const std::string requested = env ? env : "auto";
    const auto f = d::capabilities();
    const auto actual = table.selected;
    const auto expected = d::select(f, d::arithmetic_variants(), requested);
    check(actual.route == expected.route && actual.rejected == expected.rejected, "cached route");
    check(!actual.rejected || actual.route == d::Route::Baseline, "unsafe override");
    std::cout << "request=" << requested << " selected=" << d::name(actual.route)
              << " rejected=" << actual.rejected << " neon=" << f.neon
              << " avx2=" << f.avx2 << " avx512f=" << f.avx512f << std::endl;
    const auto diagnostics = pluss::codem::cpu_diagnostics();
    const auto& report = diagnostics.report;
    std::cout << report;
    check(diagnostics.passed, "CPU diagnostic numerical probe");
    const auto has = [&](const std::string& text) { return report.find(text) != std::string::npos; };
    check(has(std::string("FP32 add          ") + d::name(actual.route) + " [ok]"), "FP32 diagnostic");
    check(has(std::string("FP64 add          ") + d::name(actual.route) + " [ok]"), "FP64 diagnostic");
    check(has("MSharp CPU budget " + std::to_string(pluss::msharp::cpu_budget().workers()) + " ("), "CPU budget diagnostic");
    check(has(std::string("BLAS provider     ") + pluss::codem::native::cpu::blas::provider_name()), "provider diagnostic");
    check(has("[warn] PLUSS_CPU_DISPATCH") == actual.rejected, "dispatch rejection diagnostic");
    check(has("Baseline forced") == (requested=="baseline"), "intentional baseline diagnostic");
    if (actual.route == d::Route::Baseline) {
      check(has("FP32 exp          baseline [ok]"), "baseline math diagnostic");
      check(has("FP16 add          portable conversion [ok]"), "baseline half diagnostic");
    }
    const int old_round = std::fegetround();
    if (old_round != -1 && std::fesetround(FE_DOWNWARD)==0) {
      const auto directed = pluss::codem::cpu_diagnostics();
      std::fesetround(old_round);
      check(directed.report.find("FP32 exp          baseline [ok]")!=std::string::npos,
            "directed rounding must report scalar math");
    }
    spans(table.f32);
    spans(table.f64);
    series_cases<float>();
    series_cases<double>();
    std::cout << "dispatch tests passed\n";
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
