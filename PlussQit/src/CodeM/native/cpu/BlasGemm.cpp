#include "CodeM/native/cpu/BlasGemm.h"

#include <algorithm>
#if defined(_WIN32) && defined(_M_X64) && defined(_MSC_VER)
#include <intrin.h>
#endif
#include <cstdlib>
#include <mutex>
#include <ostream>
#include <set>
#include <complex>
#include <cstring>
#include <limits>
#include "MSharp/Parallel.h"

#ifndef PLUSSQIT_CPU_BLAS_PROVIDER
#define PLUSSQIT_CPU_BLAS_PROVIDER 0
#endif

#define PLUSSQIT_CPU_BLAS_PROVIDER_NONE 0
#define PLUSSQIT_CPU_BLAS_PROVIDER_ACCELERATE 1
#define PLUSSQIT_CPU_BLAS_PROVIDER_OPENBLAS 2
#define PLUSSQIT_CPU_BLAS_PROVIDER_ONEMKL 3
#define PLUSSQIT_CPU_BLAS_PROVIDER_CBLAS 4

#if (PLUSSQIT_CPU_BLAS_PROVIDER == PLUSSQIT_CPU_BLAS_PROVIDER_ACCELERATE)
  #include <Accelerate/Accelerate.h>
  #define PLUSSQIT_HAS_CBLAS_BACKEND 1
#elif (PLUSSQIT_CPU_BLAS_PROVIDER == PLUSSQIT_CPU_BLAS_PROVIDER_ONEMKL)
  #if __has_include(<mkl.h>)
    #include <mkl.h>
    #define PLUSSQIT_HAS_CBLAS_BACKEND 1
  #elif __has_include(<mkl_cblas.h>)
    #include <mkl_cblas.h>
    #define PLUSSQIT_HAS_CBLAS_BACKEND 1
  #elif __has_include(<cblas.h>)
    #include <cblas.h>
    #define PLUSSQIT_HAS_CBLAS_BACKEND 1
  #else
    #define PLUSSQIT_HAS_CBLAS_BACKEND 0
  #endif
#elif (PLUSSQIT_CPU_BLAS_PROVIDER == PLUSSQIT_CPU_BLAS_PROVIDER_OPENBLAS) || \
      (PLUSSQIT_CPU_BLAS_PROVIDER == PLUSSQIT_CPU_BLAS_PROVIDER_CBLAS)
  #if __has_include(<cblas.h>)
    #include <cblas.h>
    #define PLUSSQIT_HAS_CBLAS_BACKEND 1
  #else
    #define PLUSSQIT_HAS_CBLAS_BACKEND 0
  #endif
#else
  #define PLUSSQIT_HAS_CBLAS_BACKEND 0
#endif

namespace pluss::codem::native::cpu::blas {
namespace {

constexpr bool in_int_range_(std::int64_t v) noexcept {
  return (v >= 0) && (v <= static_cast<std::int64_t>(std::numeric_limits<int>::max()));
}

} // namespace

#if PLUSSQIT_HAS_CBLAS_BACKEND && (PLUSSQIT_CPU_BLAS_PROVIDER == PLUSSQIT_CPU_BLAS_PROVIDER_OPENBLAS)
extern "C" void openblas_set_num_threads(int);
extern "C" int openblas_get_num_threads(void);
extern "C" char* openblas_get_corename(void);
namespace {
#if defined(_WIN32) && defined(_M_X64) && defined(_MSC_VER) && defined(OPENBLAS_VERSION)
// The deps-7 Windows archive crashes inside 256-square DGEMM on these
// virtual EPYC models. Retire this exception when qualifying a new pack.
bool core_override = false;
void select_windows_core() {
  const char* version = std::strstr(OPENBLAS_VERSION, "0.3.34");
  if (!version || (version[6] && version[6] != ' ')) return;
  if (std::getenv("OPENBLAS_CORETYPE")) return;
  int regs[4];
  __cpuid(regs, static_cast<int>(0x80000000u));
  if (static_cast<unsigned>(regs[0]) < 0x80000004u) return;
  char brand[49]{};
  for (int i = 0; i < 3; ++i) {
    __cpuid(regs, static_cast<int>(0x80000002u + i));
    std::memcpy(brand + 16*i, regs, 16);
  }
  if (!std::strstr(brand, "AMD EPYC 9V45 ") && !std::strstr(brand, "AMD EPYC 9V74 ")) return;
  core_override = _putenv_s("OPENBLAS_CORETYPE", "Sandybridge") == 0;
}

// The static OpenBLAS library reads its environment before regular C++
// constructors. Select the core during library initialization.
#pragma init_seg(lib)
struct EarlyCore {
  EarlyCore() { select_windows_core(); }
};
const EarlyCore early_core;
#pragma init_seg(user)
#endif
// OpenBLAS starts one thread per core. On a machine with 100 or more cores, the factorisations (LU, inverse, solve) run
// several times slower with all of them than with a few dozen, because every small panel step wakes every thread, and
// switching the count back and forth per call costs more than it saves. So the default is kMaxThreads for the whole run.
// A program that sets OPENBLAS_NUM_THREADS, GOTO_NUM_THREADS or OMP_NUM_THREADS keeps its own choice.
constexpr int kMaxThreads = 32;
struct ThreadCap_ {
  ThreadCap_() {
#if defined(_WIN32) && defined(_M_X64) && defined(_MSC_VER) && defined(OPENBLAS_VERSION)
    if (core_override) {
      (void)openblas_get_num_threads();
      (void)openblas_get_corename();
      _putenv_s("OPENBLAS_CORETYPE", "");
    }
#endif
    if (std::getenv("OPENBLAS_NUM_THREADS") || std::getenv("GOTO_NUM_THREADS") || std::getenv("OMP_NUM_THREADS")) return;
    const int cap = static_cast<int>(std::min<unsigned>(kMaxThreads, pluss::msharp::cpu_budget().workers()));
    if (openblas_get_num_threads() > cap) openblas_set_num_threads(cap);
  }
};
const ThreadCap_ thread_cap_;
}  // namespace


namespace {
// The solvers that are bound by memory traffic or by small steps (symmetric eigenvalues, small factorisations) run
// several times faster on a few threads than on 32. They ask for a lower count for the length of one call
// (pluss_blas_threads_enter / pluss_blas_threads_leave); the count is put back when the last such call ends, and while
// calls overlap, the lowest request holds. A program that sets one of the thread variables keeps its own count.
std::mutex g_scope_mutex;
std::multiset<int> g_scope_requests;
int g_scope_saved = 0;
int g_scope_applied = 0;

bool scope_enabled_() {
  static const bool on = !(std::getenv("OPENBLAS_NUM_THREADS") || std::getenv("GOTO_NUM_THREADS") || std::getenv("OMP_NUM_THREADS"));
  return on;
}

void scope_apply_() {  // g_scope_mutex is held
  const int target = g_scope_requests.empty() ? g_scope_saved : std::min(*g_scope_requests.begin(), g_scope_saved);
  if (target != g_scope_applied) {
    openblas_set_num_threads(target);
    g_scope_applied = target;
  }
}
}  // namespace

extern "C" void pluss_blas_threads_enter(int threads) {
  if (threads < 1 || !scope_enabled_()) return;
  const std::lock_guard<std::mutex> lock(g_scope_mutex);
  if (g_scope_requests.empty()) g_scope_saved = g_scope_applied = openblas_get_num_threads();
  g_scope_requests.insert(threads);
  scope_apply_();
}

extern "C" void pluss_blas_threads_leave(int threads) {
  if (threads < 1 || !scope_enabled_()) return;
  const std::lock_guard<std::mutex> lock(g_scope_mutex);
  const auto it = g_scope_requests.find(threads);
  if (it != g_scope_requests.end()) g_scope_requests.erase(it);
  scope_apply_();
}
#else
extern "C" void pluss_blas_threads_enter(int) {}
extern "C" void pluss_blas_threads_leave(int) {}
#endif

Provider provider() noexcept {
#if PLUSSQIT_HAS_CBLAS_BACKEND
  #if (PLUSSQIT_CPU_BLAS_PROVIDER == PLUSSQIT_CPU_BLAS_PROVIDER_ACCELERATE)
  return Provider::Accelerate;
  #elif (PLUSSQIT_CPU_BLAS_PROVIDER == PLUSSQIT_CPU_BLAS_PROVIDER_OPENBLAS)
  return Provider::OpenBLAS;
  #elif (PLUSSQIT_CPU_BLAS_PROVIDER == PLUSSQIT_CPU_BLAS_PROVIDER_ONEMKL)
  return Provider::OneMKL;
  #else
  return Provider::CBLAS;
  #endif
#else
  return Provider::None;
#endif
}

const char* provider_name() noexcept {
  switch (provider()) {
    case Provider::Accelerate: return "Accelerate";
    case Provider::OpenBLAS: return "OpenBLAS";
    case Provider::OneMKL: return "oneMKL";
    case Provider::CBLAS: return "CBLAS";
    case Provider::None:
    default: return "None";
  }
}

#if PLUSSQIT_HAS_CBLAS_BACKEND && (PLUSSQIT_CPU_BLAS_PROVIDER == PLUSSQIT_CPU_BLAS_PROVIDER_OPENBLAS)
extern "C" char* openblas_get_config(void);
#endif

void print_runtime(std::ostream& out) {
#if PLUSSQIT_HAS_CBLAS_BACKEND && (PLUSSQIT_CPU_BLAS_PROVIDER == PLUSSQIT_CPU_BLAS_PROVIDER_OPENBLAS)
  out << openblas_get_config() << " core=" << openblas_get_corename()
      << " threads=" << openblas_get_num_threads() << std::endl;
#else
  out << provider_name() << std::endl;
#endif
}

bool available() noexcept {
  return provider() != Provider::None;
}

namespace {
#if PLUSSQIT_HAS_CBLAS_BACKEND
struct GemmScope {
#if PLUSSQIT_CPU_BLAS_PROVIDER == PLUSSQIT_CPU_BLAS_PROVIDER_OPENBLAS
  // Reuse solver coordination so overlapping worker calls share the lowest cap.
  bool nested = pluss::msharp::parallel_worker_flag() || pluss::msharp::pool_thread_flag();
  GemmScope() { if (nested) pluss_blas_threads_enter(1); }
  ~GemmScope() { if (nested) pluss_blas_threads_leave(1); }
#endif
};

bool fits(Layout layout, std::int64_t rows, std::int64_t cols) noexcept {
  return in_int_range_(layout.leading) && layout.leading >= (layout.transposed ? rows : cols);
}
auto operation(Layout layout) noexcept {
  return layout.transposed ? CblasTrans : CblasNoTrans;
}
#endif
} // namespace

bool gemm_f32(const float* a, const float* b, float* c,
              std::int64_t m, std::int64_t n, std::int64_t k) noexcept {
  return gemm_f32(a, b, c, m, n, k, {k}, {n});
}

bool gemm_f32(const float* a, const float* b, float* c,
              std::int64_t m, std::int64_t n, std::int64_t k, Layout left, Layout right) noexcept {
#if PLUSSQIT_HAS_CBLAS_BACKEND
  if (!in_int_range_(m) || !in_int_range_(n) || !in_int_range_(k)) return false;
  if (m == 0 || n == 0) return true;
  if (k == 0) { for (std::int64_t i = 0; i < m * n; ++i) c[i] = 0; return true; }  // empty inner dimension: the product is zero (BLAS rejects lda = 0)
  if (!fits(left, m, k) || !fits(right, k, n)) return false;
  [[maybe_unused]] GemmScope scope;
  cblas_sgemm(CblasRowMajor, operation(left), operation(right),
              static_cast<int>(m), static_cast<int>(n), static_cast<int>(k),
              1.0f, a, static_cast<int>(left.leading), b, static_cast<int>(right.leading),
              0.0f, c, static_cast<int>(n));
  return true;
#else
  (void)left; (void)right;
  (void)a;
  (void)b;
  (void)c;
  (void)m;
  (void)n;
  (void)k;
  return false;
#endif
}

bool gemm_f64(const double* a, const double* b, double* c,
              std::int64_t m, std::int64_t n, std::int64_t k) noexcept {
  return gemm_f64(a, b, c, m, n, k, {k}, {n});
}

bool gemm_f64(const double* a, const double* b, double* c,
              std::int64_t m, std::int64_t n, std::int64_t k, Layout left, Layout right) noexcept {
#if PLUSSQIT_HAS_CBLAS_BACKEND
  if (!in_int_range_(m) || !in_int_range_(n) || !in_int_range_(k)) return false;
  if (m == 0 || n == 0) return true;
  if (k == 0) { for (std::int64_t i = 0; i < m * n; ++i) c[i] = 0; return true; }  // empty inner dimension: the product is zero (BLAS rejects lda = 0)
  if (!fits(left, m, k) || !fits(right, k, n)) return false;
  [[maybe_unused]] GemmScope scope;
  cblas_dgemm(CblasRowMajor, operation(left), operation(right),
              static_cast<int>(m), static_cast<int>(n), static_cast<int>(k),
              1.0, a, static_cast<int>(left.leading), b, static_cast<int>(right.leading),
              0.0, c, static_cast<int>(n));
  return true;
#else
  (void)left; (void)right;
  (void)a;
  (void)b;
  (void)c;
  (void)m;
  (void)n;
  (void)k;
  return false;
#endif
}

bool gemm_c64(const void* a, const void* b, void* c, std::int64_t m, std::int64_t n, std::int64_t k) noexcept {
  return gemm_c64(a, b, c, m, n, k, {k}, {n});
}

bool gemm_c64(const void* a, const void* b, void* c, std::int64_t m, std::int64_t n, std::int64_t k, Layout left, Layout right) noexcept {
#if PLUSSQIT_HAS_CBLAS_BACKEND
  if (!in_int_range_(m) || !in_int_range_(n) || !in_int_range_(k)) return false;
  if (m == 0 || n == 0) return true;
  if (k == 0) { std::memset(c, 0, static_cast<std::size_t>(m * n) * 2 * sizeof(float)); return true; }
  // std::complex has the layout of a pair; the pointer types follow whichever prototype the BLAS header declares.
  const std::complex<float> alpha{1.0f, 0.0f}, beta{0.0f, 0.0f};
  if (!fits(left, m, k) || !fits(right, k, n)) return false;
  [[maybe_unused]] GemmScope scope;
  cblas_cgemm(CblasRowMajor, operation(left), operation(right),
              static_cast<int>(m), static_cast<int>(n), static_cast<int>(k),
              &alpha, static_cast<const std::complex<float>*>(a), static_cast<int>(left.leading),
              static_cast<const std::complex<float>*>(b), static_cast<int>(right.leading), &beta,
              static_cast<std::complex<float>*>(c), static_cast<int>(n));
  return true;
#else
  (void)left; (void)right;
  (void)a; (void)b; (void)c; (void)m; (void)n; (void)k;
  return false;
#endif
}

bool gemm_c128(const void* a, const void* b, void* c, std::int64_t m, std::int64_t n, std::int64_t k) noexcept {
  return gemm_c128(a, b, c, m, n, k, {k}, {n});
}

bool gemm_c128(const void* a, const void* b, void* c, std::int64_t m, std::int64_t n, std::int64_t k, Layout left, Layout right) noexcept {
#if PLUSSQIT_HAS_CBLAS_BACKEND
  if (!in_int_range_(m) || !in_int_range_(n) || !in_int_range_(k)) return false;
  if (m == 0 || n == 0) return true;
  if (k == 0) { std::memset(c, 0, static_cast<std::size_t>(m * n) * 2 * sizeof(double)); return true; }
  const std::complex<double> alpha{1.0, 0.0}, beta{0.0, 0.0};
  if (!fits(left, m, k) || !fits(right, k, n)) return false;
  [[maybe_unused]] GemmScope scope;
  cblas_zgemm(CblasRowMajor, operation(left), operation(right),
              static_cast<int>(m), static_cast<int>(n), static_cast<int>(k),
              &alpha, static_cast<const std::complex<double>*>(a), static_cast<int>(left.leading),
              static_cast<const std::complex<double>*>(b), static_cast<int>(right.leading), &beta,
              static_cast<std::complex<double>*>(c), static_cast<int>(n));
  return true;
#else
  (void)left; (void)right;
  (void)a; (void)b; (void)c; (void)m; (void)n; (void)k;
  return false;
#endif
}

bool gemm(const float* a, bool transpose_a, const float* b, bool transpose_b, float* c,
          std::int64_t m, std::int64_t n, std::int64_t k, float beta) noexcept {
#if PLUSSQIT_HAS_CBLAS_BACKEND
  if (!in_int_range_(m) || !in_int_range_(n) || !in_int_range_(k)) return false;
  if (m == 0 || n == 0) return true;
  if (k == 0) { for (std::int64_t i = 0; i < m * n; ++i) c[i] = beta == 0 ? 0 : beta * c[i]; return true; }
  [[maybe_unused]] GemmScope scope;
  cblas_sgemm(CblasRowMajor, transpose_a ? CblasTrans : CblasNoTrans, transpose_b ? CblasTrans : CblasNoTrans,
              static_cast<int>(m), static_cast<int>(n), static_cast<int>(k),
              1.0f, a, static_cast<int>(transpose_a ? m : k), b, static_cast<int>(transpose_b ? k : n),
              beta, c, static_cast<int>(n));
  return true;
#else
  (void)a; (void)transpose_a; (void)b; (void)transpose_b; (void)c; (void)m; (void)n; (void)k; (void)beta;
  return false;
#endif
}

bool gemm(const double* a, bool transpose_a, const double* b, bool transpose_b, double* c,
          std::int64_t m, std::int64_t n, std::int64_t k, double beta) noexcept {
#if PLUSSQIT_HAS_CBLAS_BACKEND
  if (!in_int_range_(m) || !in_int_range_(n) || !in_int_range_(k)) return false;
  if (m == 0 || n == 0) return true;
  if (k == 0) { for (std::int64_t i = 0; i < m * n; ++i) c[i] = beta == 0 ? 0 : beta * c[i]; return true; }
  [[maybe_unused]] GemmScope scope;
  cblas_dgemm(CblasRowMajor, transpose_a ? CblasTrans : CblasNoTrans, transpose_b ? CblasTrans : CblasNoTrans,
              static_cast<int>(m), static_cast<int>(n), static_cast<int>(k),
              1.0, a, static_cast<int>(transpose_a ? m : k), b, static_cast<int>(transpose_b ? k : n),
              beta, c, static_cast<int>(n));
  return true;
#else
  (void)a; (void)transpose_a; (void)b; (void)transpose_b; (void)c; (void)m; (void)n; (void)k; (void)beta;
  return false;
#endif
}

} // namespace pluss::codem::native::cpu::blas

