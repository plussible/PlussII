// Raw single-worker SIMD timings for distributions with different lane mixing.
#include "CodeM/native/cpu/VectorMath.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <random>
#include <vector>

using namespace pluss::codem::native::cpu::math_span;
template<Op op,class T>
void measure(const char* label,const std::vector<T>& x) {
  using Clock=std::chrono::steady_clock;
  std::vector<T> y(x.size());
  apply<op>(x.data(),y.data(),x.size());
  std::array<double,21> times;
  double check=0.;
  for (unsigned i=0;i<times.size();++i) {
    const auto start=Clock::now();
    apply<op>(x.data(),y.data(),x.size());
    times[i]=std::chrono::duration<double,std::micro>(Clock::now()-start).count();
    check+=y[i*79];
  }
  std::sort(times.begin(),times.end());
  std::cout<<label<<','<<times[times.size()/2]<<','<<check<<'\n';
}

int main() {
  std::mt19937 rng(123);
  std::vector<float> x(65536);
  for (auto& v:x) v=float(int(rng()%65536)-32768)/32768.f;
  measure<Op::tanh>("inner",x);
  for (float& v:x) v*=2;
  measure<Op::tanh>("shuffled",x);
  for (unsigned i=0;i<x.size();++i) x[i]=i%2 ? 1.5f : -.5f;
  measure<Op::tanh>("alternating",x);
  for (float& v:x) v+=3;
  measure<Op::tanh>("outer",x);
  std::vector<double> a(x.size());
  for (auto& v:a) v=double(int(rng()%65536)-32768)*(.021);
  measure<Op::exp>("wide_exp",a);
}
