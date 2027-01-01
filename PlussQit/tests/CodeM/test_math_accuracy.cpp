#include <pluss/pluss.h>
#include "CodeM/native/cpu/VectorMath.h"
#include <array>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
using namespace pluss::codem::native::cpu::math_span;
template<class T> using UInt=std::conditional_t<sizeof(T)==4,std::uint32_t,std::uint64_t>;
template<class T>
UInt<T> distance(T got,T ref) {
  if (std::isnan(ref) && std::isnan(got)) return 0;
  if (std::signbit(ref)==std::signbit(got)) {
    if (got==ref) return 0;
    if (std::isfinite(ref) && std::isfinite(got)) {
      auto a=std::bit_cast<UInt<T>>(got), b=std::bit_cast<UInt<T>>(ref);
      return a<b ? b-a : a-b;
    }
  }
  return ~UInt<T>(0);
}

// The long double sine and cosine of an x86 Apple system reduce the argument with a 66-bit value of pi, so they are wrong
// near every multiple of pi and for large arguments (the sine of the largest FP32 value comes out as 0.98 instead of -0.52).
// There the reference for |x| above pi/4 (where the long double function must reduce the argument) is the double-precision
// library result, which reduces exactly. On every other system the long double result is the reference.
template<Op op,class T>
T reference(T x) {
#if defined(__APPLE__) && defined(__x86_64__)
  if constexpr (op==Op::sin || op==Op::cos) {
    if (std::abs(x)>T(.75)) return T(scalar<op>(static_cast<double>(x)));
  }
#endif
  return T(scalar<op>(static_cast<long double>(x)));
}

template<Op op,class T>
void test(const char* name) {
  using L=std::numeric_limits<T>;
  std::vector<T> x;
  for (T value:{T(0),T(1),T(2),T(1.25),T(20),T(700),T(.75),T(1.5),T(3.141592653589793),
                T(1.5707963267948966),L::denorm_min(),L::min(),L::max(),L::infinity(),
                L::quiet_NaN(),T(std::log(L::max())),T(std::log(L::denorm_min()))}) {
    for (T z:{value,-value}) {
      x.push_back(z);
      x.push_back(std::nextafter(z,L::infinity()));
      x.push_back(std::nextafter(z,-L::infinity()));
    }
  }
  std::mt19937_64 rng(42);
  for (int i=0;i<65536;++i) {
    x.push_back(std::bit_cast<T>(UInt<T>(rng())));
    double range=op==Op::exp ? (sizeof(T)==4 ? 90 : 710) : op==Op::tanh ? 21 : 2;
    x.push_back(T(std::uniform_real_distribution<double>(-range,range)(rng)));
  }
  x.push_back(1);
  std::vector<T> actual(x.size());
  apply<op>(x.data(),actual.data(),x.size());
  if constexpr (op==Op::sqrt) {
    // Exercise the public dense kernel too, including MSharp chunk boundaries.
    auto y=pluss::make_series(x).sqrt().template host<T>();
    if (y.size()!=x.size()) throw std::runtime_error("Series::sqrt size");
    UInt<T> public_worst=0;
    for (std::size_t i=0;i<x.size();++i) {
      T expected=T(std::sqrt(static_cast<long double>(x[i])));
      public_worst=std::max(public_worst,distance(y[i],expected));
    }
    std::cout<<"Series::sqrt bits="<<sizeof(T)*8<<" worst_ulp="<<public_worst<<std::endl;
    if (public_worst>1) throw std::runtime_error("Series::sqrt accuracy");
  }
  UInt<T> worst=0;
  T sample=0;
  for (std::size_t i=0;i<x.size();++i) {
    auto err=distance(actual[i],reference<op,T>(x[i]));
    if (err>worst) {worst=err;sample=x[i];}
  }
  std::cout<<name<<" bits="<<sizeof(T)*8<<" worst_ulp="<<worst<<" x="<<sample<<std::endl;
  if (worst>(op==Op::sqrt ? 1 : sizeof(T)==4 ? 1 : 4)) throw std::runtime_error(name);
}

template<class T>
void affine_cases() {
  using L=std::numeric_limits<T>;
  for (int n:{1,7,8,31,32,257,65539}) {
    std::vector<T> data(n);
    for (int i=0;i<n;++i) data[i]=T((i*71)%419-209)/T(16);
    if (n>8) {
      data[0]=-L::infinity();
      data[3]=L::quiet_NaN();
      data[6]=L::infinity();
      data[n-2]=L::max();
    }
    auto x=pluss::make_series(data);
    for (auto [scale,bias]:{std::pair{2.,1.},std::pair{-1.3,.7},std::pair{0.,-1.}}) {
      const auto eager=(x*scale+bias).exp();
      const auto fused=x.affexp(scale,bias);
      if (eager.scalar_type()!=fused.scalar_type() || fused.numel()!=n) throw std::runtime_error("affine metadata");
      const auto a=eager.template host<T>(),b=fused.template host<T>();
      for (int i=0;i<n;++i)
        if (distance(a[i],b[i])>(sizeof(T)==4 ? 1 : 4)) throw std::runtime_error("affexp mismatch");
    }
  }
  // Multiplication must round before cancellation with the bias.
  const T unit=T(1)/L::epsilon();
  auto near=pluss::make_series(std::vector<T>(65,1+L::epsilon()));
  for (T v:near.affexp(unit+1,-(unit+2)).template host<T>())
    if (v!=T(1)) throw std::runtime_error("contracted affine product");
  auto x=pluss::make_series(std::vector<T>(39,T(.5))).reshape({3,13});
  auto view=x.transpose(0,1);
  auto y=view.affexp(2.,1.);
  if (y.size(0)!=13 || y.size(1)!=3) throw std::runtime_error("affine transpose");
  x.tracks_slope_(true);
  x.affexp(-2.,1.).sum().reverse();
  for (T g:x.sensitivity().template host<T>())
    if (g!=T(-2)) throw std::runtime_error("affexp gradient");
}

template<class T>
void run() {
  affine_cases<T>();
  test<Op::exp,T>("exp");
  test<Op::log,T>("log");
  test<Op::sin,T>("sin");
  test<Op::cos,T>("cos");
  test<Op::tanh,T>("tanh");
  test<Op::sqrt,T>("sqrt");
  auto a=pluss::make_series(std::vector<T>(39,T(.5))).reshape({3,13});
  a.tracks_slope_(true);
  auto v=a.transpose(0,1);
  (v.exp()+v.log()+v.sin()+v.cos()+v.tanh()+v.sqrt()).sum().reverse();
  double expected=std::exp(.5)+2+std::cos(.5)-std::sin(.5)+1-std::pow(std::tanh(.5),2)+.5/std::sqrt(.5);
  for (T d:a.sensitivity().template host<T>())
    if (!(std::abs(d-expected)<32*std::numeric_limits<T>::epsilon())) throw std::runtime_error("math gradient");
}
}
// Random bit patterns mixed with negative values exercise the exceptional
// vector branch. This separate positive-only grid exercises every fast lane.
void positive_roots() {
  constexpr int n=1<<20;
  std::vector<double> x(n),y(n);
  std::mt19937_64 rng(99);
  for (int i=0;i<n;++i) {
    auto bits=(rng()&0x000fffffffffffffULL) | ((64+rng()%1918)<<52);
    x[i]=std::bit_cast<double>(bits);
  }
  apply<Op::sqrt>(x.data(),y.data(),n);
  unsigned differences=0;
  for (int i=0;i<n;++i) {
    auto ulp=distance(y[i],std::sqrt(x[i]));
    if (ulp>1) throw std::runtime_error("positive sqrt");
    differences+=ulp!=0;
  }
  std::cout<<"positive sqrt hardware differences="<<differences<<"/"<<n<<std::endl;
  if (differences) throw std::runtime_error("sqrt differs from hardware on positive grid");
}

// Exercise every FP32 mantissa on both sides of log(1), including the
// normalization boundary. A random sample rarely hits cancellation cases.
void log_mantissas() {
  constexpr unsigned tile=4096;
  std::vector<float> x(tile),y(tile);
  unsigned worst=0;
  for (unsigned base=0x3f000000;base<0x40000000;base+=tile) {
    for (unsigned i=0;i<tile;++i) x[i]=std::bit_cast<float>(base+i);
    apply<Op::log>(x.data(),y.data(),tile);
    for (unsigned i=0;i<tile;++i) {
      auto error=distance(y[i],float(std::log(double(x[i]))));
      if (error>worst) worst=error;
    }
  }
  std::cout<<"FP32 log [0.5,2) worst_ulp="<<worst<<std::endl;
  if (worst>1) throw std::runtime_error("FP32 log mantissas");
}

void activation_grid() {
  constexpr int n=1<<20;
  std::vector<float> x(n),y(n);
  for (int i=0;i<n;++i) x[i]=std::bit_cast<float>(0x3fc90fdbu+i-n/2);
  apply<Op::cos>(x.data(),y.data(),n);
  for (int i=0;i<n;++i)
    if (distance(y[i],float(std::cos(double(x[i]))))>1) throw std::runtime_error("cosine cancellation");
  for (int i=0;i<n;++i) x[i]=20.f*i/n-10.f;
  apply<Op::tanh>(x.data(),y.data(),n);
  for (int i=0;i<n;++i)
    if (distance(y[i],float(std::tanh(double(x[i]))))>1) throw std::runtime_error("tanh grid");
}

// Sweep every representable positive argument through the polynomial
// transition and into the region where tanh rounds to one.
void tanh_transition() {
  constexpr unsigned tile=8192;
  // Exercise both schedules with the same arguments. An alternating
  // prefix forces mixed lanes at every supported SIMD width.
  constexpr unsigned prefix=32;
  std::vector<float> x(tile+prefix),y(tile),mixed(tile+prefix);
  for (unsigned i=0;i<prefix;++i) x[i]=i%2 ? 2.f : -.5f;
  unsigned worst=0;
  float sample=0;
  for (unsigned base=0x3e000000;base<0x41400000;base+=tile) {
    for (unsigned i=0;i<tile;++i) x[prefix+i]=std::bit_cast<float>(base+i);
    apply<Op::tanh>(x.data()+prefix,y.data(),tile);
    apply<Op::tanh>(x.data(),mixed.data(),tile+prefix);
    for (unsigned i=0;i<tile;++i) {
      const float value=x[prefix+i], ref=float(std::tanh(double(value)));
      const auto error=std::max(distance(y[i],ref),distance(mixed[prefix+i],ref));
      if (error>worst) { worst=error; sample=value; }
    }
  }
  std::cout<<"FP32 tanh [0.125,12) worst_ulp="<<worst<<" x="<<sample<<std::endl;
  if (worst>1) throw std::runtime_error("FP32 tanh transition");
}

// Probe both sides of each range-reduction boundary, including registers
// with one lane outside the vector interval and a non-vector tail.
void exp_boundaries() {
  std::vector<double> x;
  for (int k=-1010;k<=1010;++k) {
    for (double offset:{0.,.5}) {
      double z=(k+offset)*0x1.62e42fefa39efp-1;
      x.insert(x.end(),{std::nextafter(z,-INFINITY),z,std::nextafter(z,INFINITY),
                        k%2 ? 701. : -701.});
    }
  }
  for (int i=-65536;i<=65536;++i) x.push_back(i*(.347/65536));
  std::vector<double> y(x.size());
  apply<Op::exp>(x.data(),y.data(),x.size());
  std::uint64_t worst=0;
  for (std::size_t i=0;i<x.size();++i)
    worst=std::max(worst,distance(y[i],double(std::exp((long double)x[i]))));
  std::cout<<"FP64 exp boundaries worst_ulp="<<worst<<std::endl;
  if (worst>4) throw std::runtime_error("exp reduction boundaries");
}

int main() {exp_boundaries();run<float>();run<double>();positive_roots();log_mantissas();tanh_transition();activation_grid();}
