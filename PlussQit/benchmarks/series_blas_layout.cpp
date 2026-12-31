#include <pluss/pluss.h>
#include "CodeM/native/cpu/BlasGemm.h"
#include "MSharp/Parallel.h"
#include <algorithm>
#include <chrono>
#include <complex>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace blas = pluss::codem::native::cpu::blas;
using Z = std::complex<double>;
using D = pluss::ScalarType;
using S = pluss::Series;

Z value(int i, int j, bool complex) {
  return {double((i*5+j*3)%11-5), complex ? double((i*2+j)%7-3) : 0.};
}

S matrix(int rows, int cols, int mode, D dtype) {
  const bool complex = dtype == D::Complex64 || dtype == D::Complex128;
  const bool trans = mode & 1;
  const int step = mode == 4 ? 2 : 1;
  const int offset = mode >= 2 ? 1 : 0;
  const int height = trans ? cols : rows, width = trans ? rows : cols;
  const int pitch = width*step + 2*offset;
  std::vector<Z> data(height*pitch, Z(57,0));
  for (int i=0; i<rows; ++i)
    for (int j=0; j<cols; ++j)
      data[(trans ? j : i)*pitch + (trans ? i : j)*step + offset] = value(i,j,complex);
  std::vector<double> real;
  if (!complex) for (auto z : data) real.push_back(z.real());
  auto x = (complex ? pluss::make_series(data) : pluss::make_series(real)).to(dtype).reshape({height,pitch});
  if (offset) x = x.slice(1,offset,offset+width*step,step);
  return trans ? x.transpose(0,1) : x;
}

template<class T>
void check(D dtype) {
  for (int a=0; a<5; ++a) for (int b=0; b<5; ++b) {
    auto out = matrix(3,7,a,dtype).matmul(matrix(7,5,b,dtype));
    auto p = reinterpret_cast<const T*>(out.raw_data());
    const bool complex = dtype == D::Complex64 || dtype == D::Complex128;
    for (int i=0; i<3; ++i) for (int j=0; j<5; ++j) {
      Z expected{};
      for (int k=0; k<7; ++k) expected += value(i,k,complex)*value(k,j,complex);
      if (Z(p[i*5+j]) != expected) throw std::runtime_error("incorrect strided GEMM");
    }
  }
}

template<class F>
double median(F f) {
  std::vector<double> times;
  for (int i=0; i<25; ++i) {
    auto start = std::chrono::steady_clock::now();
    decltype(auto) out = f();
    auto stop = std::chrono::steady_clock::now();
    if (out.numel()!=65536) throw std::runtime_error("shape");
    if (i>=4) times.push_back(std::chrono::duration<double,std::micro>(stop-start).count());
  }
  std::sort(times.begin(), times.end());
  return times[times.size()/2];
}

template<class T>
void bench(D dtype) {
  for (int mode=0; mode<4; ++mode) {
    auto a = matrix(256,256,mode&1,dtype), b = matrix(256,256,mode>>1,dtype);
    std::cout << "bits=" << sizeof(T)*8 << " mode=" << mode << std::flush;
    auto out = a.matmul(b);
    auto p = reinterpret_cast<const T*>(out.raw_data());
    for (int i=0; i<256; ++i) for (int j=0; j<256; ++j) {
      double expected = 0;
      for (int k=0; k<256; ++k) expected += value(i,k,false).real()*value(k,j,false).real();
      if (p[i*256+j]!=expected) throw std::runtime_error("incorrect 256 GEMM");
    }
    if (blas::available()) {
      const auto* x = reinterpret_cast<const T*>(a.raw_data());
      const auto* y = reinterpret_cast<const T*>(b.raw_data());
      auto* z = reinterpret_cast<T*>(out.raw_data());
      blas::Layout left{256,bool(mode&1)}, right{256,bool(mode&2)};
      double raw = median([&]() -> const S& {
        bool ok;
        if constexpr (std::is_same_v<T,double>) ok = blas::gemm_f64(x,y,z,256,256,256,left,right);
        else ok = blas::gemm_f32(x,y,z,256,256,256,left,right);
        if (!ok) throw std::runtime_error("direct BLAS rejected");
        return out;
      });
      std::cout << " raw_us=" << raw;
    }
    std::cout << " us=" << median([&]{return a.matmul(b);})
              << " packed_us=" << median([&]{return a.contiguous().matmul(b.contiguous());}) << std::endl;
  }
}

// The same storage feeds both operands. A plain transpose must preserve
// the two gradient contributions and the values of the input.
void check_shared_storage() {
  auto x = pluss::make_series({1.,2.,3.,4.,5.,6.}).to(D::Float64).reshape({2,3});
  x.tracks_slope_(true);
  auto y = x.transpose(0,1).matmul(x);
  y.sum().reverse();
  auto dx = x.sensitivity().contiguous();
  const auto* grad = reinterpret_cast<const double*>(dx.raw_data());
  const auto* data = reinterpret_cast<const double*>(x.raw_data());
  for (int i=0; i<6; ++i)
    if (data[i] != i+1 || grad[i] != (i<3 ? 12 : 30))
      throw std::runtime_error("shared transpose input or sensitivity");
}

int main() {
  std::cout << "provider=" << blas::provider_name() << " workers=" << pluss::msharp::cpu_budget().workers() << std::endl;
  blas::print_runtime(std::cout);
  bench<double>(D::Float64);
  bench<float>(D::Float32);
  check<float>(D::Float32);
  check<double>(D::Float64);
  check<std::complex<float>>(D::Complex64);
  check<Z>(D::Complex128);
  check<int>(D::Int32);
  check_shared_storage();
  pluss::msharp::parallel_for(0, 4, 1, [](auto first, auto last) {
    for (auto i=first; i<last; ++i) check<double>(D::Float64);
  });
  double one = 1;
  if (blas::gemm_f64(&one,&one,&one,1,1,1,{0},{1}) ||
      blas::gemm_f64(&one,&one,&one,1,1,1,{1},{1LL<<34})) throw std::runtime_error("invalid leading dimension");
  if (blas::available() && (!blas::gemm_f64(&one,&one,&one,1,1,0) || one!=0)) throw std::runtime_error("empty inner");
  std::cout << "layout checks passed" << std::endl;
}
