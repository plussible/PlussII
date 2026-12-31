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
    T expected=T(scalar<op>(static_cast<long double>(x[i])));
    auto err=distance(actual[i],expected);
    if (err>worst) {worst=err;sample=x[i];}
  }
  std::cout<<name<<" bits="<<sizeof(T)*8<<" worst_ulp="<<worst<<" x="<<sample<<std::endl;
  if (worst>(op==Op::sqrt ? 1 : sizeof(T)==4 ? 1 : 4)) throw std::runtime_error(name);
}

template<class T>
void run() {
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

int main() {run<float>();run<double>();positive_roots();log_mantissas();activation_grid();}
