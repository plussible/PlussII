// CPU pass 1. Build through Pluss. See Benchmarks/PlussQit/SERIES_CPU_BENCHMARKING.md.
#include <pluss/pluss.h>
#include "CodeM/native/cpu/BlasGemm.h"
#include "MSharp/Parallel.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif

namespace {
using pluss::Series;
namespace blas = pluss::codem::native::cpu::blas;
using Clock = std::chrono::steady_clock;
volatile unsigned char sink;
std::ofstream values;

struct SerialScope {
  bool old = pluss::msharp::parallel_worker_flag();
  explicit SerialScope(bool serial) {
    // Use the existing nested-call path without modifying the runtime.
    if (serial) pluss::msharp::parallel_worker_flag() = true;
  }
  ~SerialScope() { pluss::msharp::parallel_worker_flag() = old; }
};

template<class T>
Series input(int rows, int cols, int seed) {
  std::vector<T> a(static_cast<std::size_t>(rows) * cols);
  for (std::size_t i = 0; i < a.size(); ++i)
    a[i] = T(int((i * 73 + seed * 19) % 251) - 125) / T(64);
  return pluss::make_series(a).reshape({rows, cols});
}

// Keep the result alive through the timestamp. Validation and file IO are untimed.
template<class T, class F>
void measure(const char* op, int m, int n, int k, int reps, F fn) {
#if defined(_WIN32)
  // Leave a case marker even when Windows terminates the process before stdout flushes.
  std::cerr << "benchmark FP" << 8*sizeof(T) << ' ' << op << ' ' << m << 'x' << n << 'x' << k << std::endl;
#endif
  auto y = fn();
  // Store masks in the input dtype for binary comparison only, outside timing.
  if (std::string(op)=="gt_row") {
    if (y.scalar_type()!=pluss::ScalarType::Bool) throw std::runtime_error("expected boolean comparison");
    y=y.to(sizeof(T)==4 ? pluss::ScalarType::Float32 : pluss::ScalarType::Float64);
  }
  if (y.numel() == 0 || y.scalar_type() != (sizeof(T)==4 ? pluss::ScalarType::Float32 : pluss::ScalarType::Float64))
    throw std::runtime_error(std::string("unexpected output for ") + op);
  if (values.is_open()) {
    auto contiguous = y.contiguous();
    values.write(reinterpret_cast<const char*>(contiguous.raw_data()), y.numel() * sizeof(T));
  }
  std::vector<double> samples;
  samples.reserve(reps);
  for (int i = -2; i < reps; ++i) {
    const auto t = Clock::now();
    auto result = fn();
    sink = *reinterpret_cast<const volatile unsigned char*>(result.raw_data());
    const auto dt = std::chrono::duration<double, std::micro>(Clock::now()-t).count();
    if (i >= 0) samples.push_back(dt);
  }
  std::sort(samples.begin(), samples.end());
  std::cout << "{\"op\":\"" << op << "\",\"bits\":" << 8*sizeof(T)
            << ",\"m\":" << m << ",\"n\":" << n << ",\"k\":" << k
            << ",\"count\":" << y.numel() << ",\"reps\":" << reps
            << ",\"median_us\":" << samples[reps/2]
            << ",\"p95_us\":" << samples[(95*reps-1)/100] << "}\n";
}

template<class T>
void suite(bool quick, bool non_matrix) {
  const int reps = quick ? 5 : 31;
  for (int size : {1024, 100000, 1048576}) {
    auto a = input<T>(1,size,1), b = input<T>(1,size,2);
    const int r = quick ? reps : size < 10000 ? 201 : reps;
    auto test = [&](const char* op, auto fn) { measure<T>(op,1,size,0,r,fn); };
    test("add",[&]{return a.add(b);});
    test("mul",[&]{return a.mul(b);});
    test("sub",[&]{return a.sub(b);});
    auto positive = b.add(3.0);
    test("div",[&]{return a.div(positive);});
    test("exp",[&]{return a.exp();});
    auto domain = a.add(2.);
    test("log",[&]{return domain.log();});
    test("sqrt",[&]{return domain.sqrt();});
    test("cos",[&]{return a.cos();});
    test("tanh",[&]{return a.tanh();});
    test("sin",[&]{return a.sin();});
    test("sigmoid",[&]{return a.sigmoid();});
    test("gelu_tanh",[&]{return a.gelu(true);});
    test("relu",[&]{return a.relu();});
    test("sum",[&]{return a.sum();});
    test("mean",[&]{return a.mean();});
    test("var",[&]{return a.var(true);});
    test("amax",[&]{return a.amax();});
    test("amin",[&]{return a.amin();});
    test("std",[&]{return a.std(true);});
  }
  const int m = quick ? 32 : 1000, n = quick ? 127 : 1000;
  auto x = input<T>(m,n,1), row = input<T>(1,n,2);
  auto view = x.transpose(0,1);
  auto test = [&](const char* op, auto fn) { measure<T>(op,m,n,0,reps,fn); };
  test("broadcast",[&]{return x.add(row);});
  auto mask = row.gt(0.0);
  test("gt_row",[&]{return x.gt(row);});
  test("where_row",[&]{return pluss::series::where(mask,x,row);});
  test("scalar_add",[&]{return x.add(2.0);});
  test("transpose_sum",[&]{return view.sum(1,false);});
  test("transpose_mean",[&]{return view.mean(1,false);});
  test("row_std",[&]{return x.std(1,true,false);});
  test("row_sum",[&]{return x.sum(1,false);});
  const auto none=pluss::series::undefined();
  test("layer_norm",[&]{return x.layer_norm({n},none,none);});
  test("softmax",[&]{return x.softmax(1);});
  test("log_softmax",[&]{return x.log_softmax(1);});
  test("logsumexp",[&]{return x.logsumexp(1);});
  auto large = pluss::series::ones({2,4},x.scalar_type()) * (sizeof(T)==4 ? 1e8 : 1e16);
  measure<T>("offset",2,4,0,reps,[&]{return large.softmax(1);});
  if (non_matrix) return;
  for (int side : {32, 256, 1024}) {
    if (quick && side == 1024) continue;
    // Keep unaccelerated builds usable while retaining a large product.
    int r = side == 1024 ? (blas::available() ? 21 : 5) : reps;
    for (int cols : {side, 8}) {
      auto a = input<T>(side,side,1), b = input<T>(side,cols,2);
      measure<T>("mm",side,cols,side,r,[&]{return a.matmul(b);});
      if (!blas::available()) continue;
      auto c = pluss::series::ones({side,cols},a.scalar_type());
      auto pa = reinterpret_cast<const T*>(a.raw_data());
      auto pb = reinterpret_cast<const T*>(b.raw_data());
      auto pc = reinterpret_cast<T*>(c.raw_data());
      measure<T>("blas",side,cols,side,r,[&]{
        bool ok;
        if constexpr (std::is_same_v<T,float>) ok = blas::gemm_f32(pa,pb,pc,side,cols,side);
        else ok = blas::gemm_f64(pa,pb,pc,side,cols,side);
        if (!ok) throw std::runtime_error("BLAS declined a benchmark product");
        return c;
      });
    }
  }
}
} // namespace

int main(int argc, char** argv) {
  bool serial=false, quick=false, non_matrix=false;
  for (int i=1; i<argc; ++i) {
    const std::string arg=argv[i];
    if (arg=="--serial") serial=true;
    else if (arg=="--non-matrix") non_matrix=true;
    else if (arg=="--quick") quick=true;
    else if (arg=="--values" && i+1<argc) {
      values.exceptions(std::ios::badbit | std::ios::failbit);
      values.open(argv[++i], std::ios::binary);
    } else return 2;
  }
  SerialScope scope(serial);
  std::cout << "{\"provider\":\"" << blas::provider_name() << "\",\"hardware_threads\":"
            << std::thread::hardware_concurrency() << ",\"msharp\":\"" << (serial?"serial":"default")
            << "\",\"compiler\":\""
#if defined(__clang__)
            << "Clang " << __clang_version__
#elif defined(__GNUC__)
            << "GCC " << __VERSION__
#elif defined(_MSC_VER)
            << "MSVC " << _MSC_VER
#else
            << "unknown"
#endif
            << "\"}\n";
  suite<float>(quick, non_matrix);
  suite<double>(quick, non_matrix);
  if (values.is_open()) values.close();
  if (non_matrix) std::cout << "{\"non_matrix_complete\":true}\n";
#if defined(_WIN32)
  PROCESS_MEMORY_COUNTERS usage{};
  usage.cb=sizeof(usage);
  if (!K32GetProcessMemoryInfo(GetCurrentProcess(),&usage,sizeof(usage)))
    throw std::runtime_error("could not measure peak working set");
  std::cout << "{\"peak_rss_bytes\":" << usage.PeakWorkingSetSize << "}\n";
#else
  rusage usage{};
  if (getrusage(RUSAGE_SELF,&usage)==0)
    std::cout << "{\"peak_rss_bytes\":" << static_cast<long long>(usage.ru_maxrss)
#if !defined(__APPLE__)
              * 1024
#endif
              << "}\n";
#endif
}
