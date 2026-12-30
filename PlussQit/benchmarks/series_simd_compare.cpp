// Optional benchmark. Highway is isolated from the SDK and its public headers.
#include "CodeM/native/cpu/CpuDispatch.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>

#undef HWY_TARGET_INCLUDE
#define HWY_TARGET_INCLUDE "series_simd_compare.cpp"
#include <hwy/foreach_target.h>
#include <hwy/highway.h>

HWY_BEFORE_NAMESPACE();
namespace benchmark {
namespace HWY_NAMESPACE {
namespace hn = hwy::HWY_NAMESPACE;
namespace d = pluss::codem::native::cpu::dispatch;

template<class T, bool Multiply>
void binary(const T* a, const T* b, T* out, std::int64_t n) {
  const hn::ScalableTag<T> tag;
  const std::int64_t width = hn::Lanes(tag);
  std::int64_t i = 0;
  for (; i <= n - width; i += width) {
    const auto x = hn::LoadU(tag, a+i);
    const auto y = hn::LoadU(tag, b+i);
    hn::StoreU(Multiply ? hn::Mul(x,y) : hn::Add(x,y), tag, out+i);
  }
  for (; i < n; ++i) out[i] = Multiply ? a[i]*b[i] : a[i]+b[i];
}

template<class T>
T sum(const T* x, std::int64_t n) {
  const hn::ScalableTag<T> tag;
  const std::int64_t width = hn::Lanes(tag);
  auto acc = hn::Zero(tag);
  std::int64_t i = 0;
  for (; i <= n - width; i += width) acc = hn::Add(acc, hn::LoadU(tag, x+i));
  T value = hn::GetLane(hn::SumOfLanes(tag, acc));
  for (; i < n; ++i) value += x[i];
  return value;
}

const char* setup(d::SpanOps<float>* f32, d::SpanOps<double>* f64) {
  *f32 = {binary<float,false>, binary<float,true>, sum<float>};
  *f64 = {binary<double,false>, binary<double,true>, sum<double>};
  return hwy::TargetName(HWY_TARGET);
}
} // namespace HWY_NAMESPACE
} // namespace benchmark
HWY_AFTER_NAMESPACE();

#if HWY_ONCE
namespace benchmark {
HWY_EXPORT(setup);
namespace d = pluss::codem::native::cpu::dispatch;
volatile double sink;

template<class F>
double sample(F fn, int calls) {
  const auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < calls; ++i) sink = fn();
  return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/calls;
}

template<class T>
void compare(d::SpanOps<T> native, d::SpanOps<T> highway) {
  for (int n : {4096, 100003, 1048579}) {
    std::vector<T> a(n+1), b(n+1), out(n+1);
    T total = 0;
    for (int i = 1; i <= n; ++i) {
      a[i] = T(i%127 - 63)/64;
      b[i] = T(i%37 - 18)/16;
      total += a[i];
    }
    for (int op = 0; op < 3; ++op) {
      auto bind = [&](d::SpanOps<T> ops) {
        auto binary = op == 0 ? ops.add : ops.mul;
        return [&, binary, ops]() {
          if (op == 2) return ops.sum_native(a.data()+1, n);
          binary(a.data()+1,b.data()+1,out.data()+1,n);
          return out[n];
        };
      };
      auto left = bind(native), right = bind(highway);
      for (auto fn : {left, right}) {
        const auto result = fn();
        if (op == 2) {
          if (result != total) throw std::runtime_error("incorrect sum");
        } else {
          for (int i = 1; i <= n; ++i)
            if (out[i] != (op == 0 ? a[i]+b[i] : a[i]*b[i])) throw std::runtime_error("incorrect arithmetic");
        }
      }
      std::array<double,31> l, r;
      const int calls = std::max(1, 262144 / n);
      for (int i = 0; i < 31; ++i) {
        if (i%2 == 0) l[i] = sample(left,calls);
        r[i] = sample(right,calls);
        if (i%2) l[i] = sample(left,calls);
      }
      std::sort(l.begin(), l.end());
      std::sort(r.begin(), r.end());
      std::cout << 8*sizeof(T) << ' ' << n << ' ' << (op==0?"add":op==1?"mul":"sum")
                << ' ' << l[15] << ' ' << r[15] << '\n';
    }
  }
}

int run() {
  d::SpanOps<float> f;
  d::SpanOps<double> g;
  auto other = HWY_DYNAMIC_DISPATCH(setup)(&f,&g);
  const auto& ops = d::arithmetic();
  if (ops.selected.rejected) return 2;
  std::cout << "bits elements op " << d::name(ops.selected.route) << "_us " << other << "_us\n";
  compare(ops.f32, f);
  compare(ops.f64, g);
  return 0;
}
} // namespace benchmark
int main() { return benchmark::run(); }
#endif
