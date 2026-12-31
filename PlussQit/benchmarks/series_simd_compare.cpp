#include "CodeM/native/cpu/TypedArithmetic.h"
#include "CodeM/core/ScalarType.h"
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
#include <hwy/contrib/math/math-inl.h>

HWY_BEFORE_NAMESPACE();
namespace benchmark {
namespace HWY_NAMESPACE {
namespace hn = hwy::HWY_NAMESPACE;
namespace d = pluss::codem::native::cpu::dispatch;

template<class T,bool mask=false>
void integer_reference(const void* lhs,const void* rhs,void* out,std::int64_t n) {
  const hn::ScalableTag<T> tag;
  const auto* a=static_cast<const T*>(lhs);
  const auto* b=static_cast<const T*>(rhs);
  auto* dst=static_cast<T*>(out);
  const std::int64_t width=hn::Lanes(tag);
  std::int64_t i=0;
  for (;i+width<=n;i+=width) {
    auto x=hn::LoadU(tag,a+i), y=hn::LoadU(tag,b+i);
    if constexpr (mask) hn::StoreU(hn::And(x,y),tag,dst+i);
    else hn::StoreU(hn::Add(x,y),tag,dst+i);
  }
  for (;i<n;++i) dst[i]=mask ? (a[i]&b[i]) : T(a[i]+b[i]);
}

void integers(int size,const void* a,const void* b,void* z,std::int64_t n) {
  switch (size) {
    case 0: return integer_reference<std::uint8_t,true>(a,b,z,n);
    case 1: return integer_reference<std::uint8_t>(a,b,z,n);
    case 2: return integer_reference<std::uint16_t>(a,b,z,n);
    case 4: return integer_reference<std::uint32_t>(a,b,z,n);
    case 8: return integer_reference<std::uint64_t>(a,b,z,n);
  }
}

template<class T, int Op>
void binary(const T* a, const T* b, T* out, std::int64_t n) {
  const hn::ScalableTag<T> tag;
  const std::int64_t width = hn::Lanes(tag);
  std::int64_t i = 0;
  for (; i <= n - width; i += width) {
    const auto x = hn::LoadU(tag, a+i);
    const auto y = hn::LoadU(tag, b+i);
    if constexpr (Op==0) hn::StoreU(hn::Add(x,y),tag,out+i);
    if constexpr (Op==1) hn::StoreU(hn::Mul(x,y),tag,out+i);
    if constexpr (Op==3) hn::StoreU(hn::Sub(x,y),tag,out+i);
    if constexpr (Op==4) hn::StoreU(hn::Div(x,y),tag,out+i);
  }
  for (; i < n; ++i) out[i] = Op==0 ? a[i]+b[i] : Op==1 ? a[i]*b[i] : Op==3 ? a[i]-b[i] : a[i]/b[i];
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

template<class T>
void math_reference(int op,const T* a,T* out,std::int64_t n) {
  const hn::ScalableTag<T> tag;
  const std::int64_t width=hn::Lanes(tag);
  for (std::int64_t i=0;i<n;i+=width) {
    const auto x=hn::LoadU(tag,a+i);
    switch (op) {
      case 0: hn::StoreU(hn::Exp(tag,x),tag,out+i); break;
      case 1: hn::StoreU(hn::Log(tag,x),tag,out+i); break;
      case 2: hn::StoreU(hn::Sin(tag,x),tag,out+i); break;
      case 3: hn::StoreU(hn::Cos(tag,x),tag,out+i); break;
      case 4: hn::StoreU(hn::Tanh(tag,x),tag,out+i); break;
      case 5: hn::StoreU(hn::Sqrt(x),tag,out+i); break;
    }
  }
}
void math32(int op,const float* a,float* out,std::int64_t n) { math_reference(op,a,out,n); }
void math64(int op,const double* a,double* out,std::int64_t n) { math_reference(op,a,out,n); }

const char* setup(d::SpanOps<float>* f32, d::SpanOps<double>* f64) {
  *f32 = {binary<float,0>, binary<float,1>, sum<float>, binary<float,3>, binary<float,4>};
  *f64 = {binary<double,0>, binary<double,1>, sum<double>, binary<double,3>, binary<double,4>};
  return hwy::TargetName(HWY_TARGET);
}
} // namespace HWY_NAMESPACE
} // namespace benchmark
HWY_AFTER_NAMESPACE();

#if HWY_ONCE
#include <pluss/pluss.h>
#include "CodeM/native/cpu/VectorMath.h"
#include <cmath>
#include <limits>
namespace benchmark {
HWY_EXPORT(setup);
HWY_EXPORT(integers);
HWY_EXPORT(math32);
HWY_EXPORT(math64);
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
      b[i] = T(i%37 + 1)/16;
      total += a[i];
    }
    for (int op = 0; op < 5; ++op) {
      auto bind = [&](d::SpanOps<T> ops) {
        auto binary = op == 0 ? ops.add : op == 1 ? ops.mul : op == 3 ? ops.sub : ops.div;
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
            if (out[i] != (op == 0 ? a[i]+b[i] : op==1 ? a[i]*b[i] : op==3 ? a[i]-b[i] : a[i]/b[i])) throw std::runtime_error("incorrect arithmetic");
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
      std::cout << 8*sizeof(T) << ' ' << n << ' ' << (op==0?"add":op==1?"mul":op==2?"sum":op==3?"sub":"div")
                << ' ' << l[15] << ' ' << r[15] << '\n';
    }
  }
}

// Diagnostic only. The Highway implementation here uses native-precision
// lanes. A compensated algorithm could also be implemented with Highway.
template<class T>
void cancellation(d::SpanOps<T> highway) {
  std::vector<T> values(64, T(0));
  values[0] = std::ldexp(T(1), std::numeric_limits<T>::digits + 4);
  values[16] = 1;
  values[32] = -values[0];
  const auto result = pluss::make_series(values).sum().template item<T>();
  std::cout << "cancellation bits=" << sizeof(T)*8 << " exact=1 pluss=" << result
            << " highway_native=" << highway.sum_native(values.data(), values.size()) << "\n";
  if (result != T(1)) throw std::runtime_error("short sum lost residual");
}

template<class T,class Reference>
void compare_math(Reference reference) {
  using namespace pluss::codem::native::cpu::math_span;
  using Fn=void(*)(const T*,T*,std::int64_t);
  const Fn kernels[]={apply<Op::exp,T>,apply<Op::log,T>,apply<Op::sin,T>,
                      apply<Op::cos,T>,apply<Op::tanh,T>,apply<Op::sqrt,T>};
  const char* names[]={"exp","log","sin","cos","tanh","sqrt"};
  using U=std::conditional_t<sizeof(T)==4,std::uint32_t,std::uint64_t>;
  constexpr int n=65536;
  std::vector<T> x(n),a(n),b(n);
  for (int op=0;op<6;++op) {
    for (int i=0;i<n;++i) x[i]=T((i*73)%n+.5)/16384 - ((op==1 || op==5) ? 0 : 2);
    auto ours=[&]{ kernels[op](x.data(),a.data(),n);return a[0]; };
    auto theirs=[&]{ reference(op,x.data(),b.data(),n);return b[0]; };
    ours(); theirs();
    U u=0,v=0;
    for (int i=0;i<n;++i) {
      long double z=x[i];
      long double values[]={std::exp(z),std::log(std::abs(z)),std::sin(z),std::cos(z),
                            std::tanh(z),std::sqrt(std::abs(z))};
      U expected=std::bit_cast<U>(T(values[op]));
      auto err=[&](T value) { U got=std::bit_cast<U>(value);return got>expected ? got-expected : expected-got; };
      u=std::max(u,err(a[i])); v=std::max(v,err(b[i]));
    }
    std::array<double,9> lhs,rhs;
    for (int j=0;j<9;++j) {
      if (j%2) lhs[j]=sample(ours,4);
      rhs[j]=sample(theirs,4);
      if (!(j%2)) lhs[j]=sample(ours,4);
    }
    std::sort(lhs.begin(),lhs.end()); std::sort(rhs.begin(),rhs.end());
    std::cout<<"math "<<8*sizeof(T)<<" "<<names[op]<<" "<<lhs[4]<<" "<<rhs[4]<<" "<<u<<" "<<v<<"\n";
  }
}

// Tests storage formats without a native Highway add via the same Pluss
// converters on both sides. These are composite references, not native wins.
template<class T,bool mask=false>
void typed_trial(const char* name,d::SpanOps<float> f,d::SpanOps<double> g) {
  using namespace pluss::codem;
  constexpr int n=65539;
  auto encode=[](float x) {
    if constexpr (std::is_same_v<T,Float16>) return float16_from_float(x);
    else if constexpr (std::is_same_v<T,BFloat16>) return bfloat16_from_float(x);
    else if constexpr (std::is_same_v<T,Float8E4M3FN>) return float8e4m3fn_from_float(x);
    else if constexpr (std::is_same_v<T,Float8E5M2>) return float8e5m2_from_float(x);
    else if constexpr (std::is_same_v<T,Complex64> || std::is_same_v<T,Complex128>) return T(x,-x);
    else return T(x);
  };
  auto decode=[](T v) {
    if constexpr (std::is_same_v<T,Float16>) return float16_to_float(v);
    else if constexpr (std::is_same_v<T,BFloat16>) return bfloat16_to_float(v);
    else if constexpr (std::is_same_v<T,Float8E4M3FN>) return float8e4m3fn_to_float(v);
    else if constexpr (std::is_same_v<T,Float8E5M2>) return float8e5m2_to_float(v);
    else return float(std::real(v));
  };
  std::vector<T> a(n),b(n),x(n),y(n);
  for (int i=0;i<n;++i) {
    a[i]=encode(mask ? i%2 : i%19);
    b[i]=encode(mask ? (i/2)%2 : (i*5)%11);
  }
  auto fn=native::cpu::typed::select<T,mask ? native::cpu::typed::Op::Mask : native::cpu::typed::Op::Add>();
  auto h=HWY_DYNAMIC_DISPATCH(integers);
  auto ours=[&]{fn(a.data(),b.data(),x.data(),n);return decode(x[0]);};
  auto reference=[&]{
    if constexpr (std::is_integral_v<T>) h(mask ? 0 : sizeof(T),a.data(),b.data(),y.data(),n);
    else if constexpr (std::is_same_v<T,Complex64> || std::is_same_v<T,Complex128>) {
      using R=typename T::value_type;
      auto* lhs=reinterpret_cast<R*>(a.data());
      auto* rhs=reinterpret_cast<R*>(b.data());
      auto* dst=reinterpret_cast<R*>(y.data());
      if constexpr (sizeof(R)==4) f.add(lhs,rhs,dst,2*n);
      else g.add(lhs,rhs,dst,2*n);
    } else {
      float lhs[512],rhs[512],dst[512];
      for (int i=0;i<n;i+=512) {
        int k=std::min(512,n-i);
        for (int j=0;j<k;++j) {lhs[j]=decode(a[i+j]);rhs[j]=decode(b[i+j]);}
        f.add(lhs,rhs,dst,k);
        for (int j=0;j<k;++j) y[i+j]=encode(dst[j]);
      }
    }
    return decode(y[0]);
  };
  ours(); reference();
  if (std::memcmp(x.data(),y.data(),n*sizeof(T))) throw std::runtime_error(name);
  std::array<double,9> l,r;
  for (int j=0;j<9;++j) {
    if (j%2) l[j]=sample(ours,4);
    r[j]=sample(reference,4);
    if (!(j%2)) l[j]=sample(ours,4);
  }
  std::sort(l.begin(),l.end()); std::sort(r.begin(),r.end());
  std::cout<<"typed "<<name<<" "<<(mask ? "mul" : "add")<<" "<<l[4]<<" "<<r[4]<<"\n";
}

void compare_types(d::SpanOps<float> f,d::SpanOps<double> g) {
  using namespace pluss::codem;
  typed_trial<std::uint8_t,true>("bool",f,g);
  typed_trial<std::int8_t>("int8",f,g);
  typed_trial<std::int16_t>("int16",f,g);
  typed_trial<std::int32_t>("int32",f,g);
  typed_trial<std::int64_t>("int64",f,g);
  typed_trial<std::uint8_t>("uint8",f,g);
  typed_trial<std::uint16_t>("uint16",f,g);
  typed_trial<std::uint32_t>("uint32",f,g);
  typed_trial<std::uint64_t>("uint64",f,g);
  typed_trial<Float16>("float16",f,g);
  typed_trial<BFloat16>("bfloat16",f,g);
  typed_trial<Float8E4M3FN>("float8_e4m3fn",f,g);
  typed_trial<Float8E5M2>("float8_e5m2",f,g);
  typed_trial<Complex64>("complex64",f,g);
  typed_trial<Complex128>("complex128",f,g);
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
  cancellation(f);
  cancellation(g);
  compare_types(f,g);
  compare_math<float>(HWY_DYNAMIC_DISPATCH(math32));
  compare_math<double>(HWY_DYNAMIC_DISPATCH(math64));
  return 0;
}
} // namespace benchmark
int main() { return benchmark::run(); }
#endif
