#include "CodeM/core/Series.h"  // before the slim declaration the header below uses

#include "CodeM/native/cuda/Solvers.h"

#include "CodeM/core/Errors.h"
#include "CodeM/core/OpsInternal.h"
#include "CodeM/core/Storage.h"
#include "CodeM/native/cuda/CUDARuntime.h"
#include "CodeM/native/cuda/LinalgOps.h"

#include <algorithm>
#include <map>
#include <complex>
#include <string>
#include <type_traits>
#include <vector>

#if defined(PLUSS_CUDA_EMULATION)
#define PLUSS_SOLVERS_EMULATED 1
#elif defined(PLUSS_HAS_CUDA) && PLUSS_HAS_CUDA && __has_include(<cusolverDn.h>) && __has_include(<cublas_v2.h>) && \
    __has_include(<dlfcn.h>)
#define PLUSS_SOLVERS_CUSOLVER 1
#include <cublas_v2.h>
#include <cusolverDn.h>
#include <dlfcn.h>
#endif

#if defined(PLUSS_SOLVERS_EMULATED)
// The emulated build has no cuSOLVER; LAPACK stands in so that everything above these calls can be tried.
extern "C" {
#define PLUSS_LAPACK(T, p)                                                                                        \
  void p##potrf_(const char*, const int*, T*, const int*, int*);                                                  \
  void p##potrs_(const char*, const int*, const int*, const T*, const int*, T*, const int*, int*);                \
  void p##getrf_(const int*, const int*, T*, const int*, int*, int*);                                             \
  void p##getrs_(const char*, const int*, const int*, const T*, const int*, const int*, T*, const int*, int*);    \
  void p##trsm_(const char*, const char*, const char*, const char*, const int*, const int*, const T*, const T*,   \
                const int*, T*, const int*);                                                                      \
  void p##geqrf_(const int*, const int*, T*, const int*, T*, T*, const int*, int*);                               \
  void p##orgqr_(const int*, const int*, const int*, T*, const int*, const T*, T*, const int*, int*);             \
  void p##gesvd_(const char*, const char*, const int*, const int*, T*, const int*, T*, T*, const int*, T*,        \
                 const int*, T*, const int*, int*);                                                               \
  void p##syevd_(const char*, const char*, const int*, T*, const int*, T*, T*, const int*, int*, const int*, int*);
PLUSS_LAPACK(float, s)
PLUSS_LAPACK(double, d)
#undef PLUSS_LAPACK
#define PLUSS_LAPACK_COMPLEX(T, R, p)                                                                             \
  void p##potrf_(const char*, const int*, T*, const int*, int*);                                                  \
  void p##potrs_(const char*, const int*, const int*, const T*, const int*, T*, const int*, int*);                \
  void p##getrf_(const int*, const int*, T*, const int*, int*, int*);                                             \
  void p##getrs_(const char*, const int*, const int*, const T*, const int*, const int*, T*, const int*, int*);    \
  void p##trsm_(const char*, const char*, const char*, const char*, const int*, const int*, const T*, const T*,   \
                const int*, T*, const int*);                                                                      \
  void p##geqrf_(const int*, const int*, T*, const int*, T*, T*, const int*, int*);                               \
  void p##ungqr_(const int*, const int*, const int*, T*, const int*, const T*, T*, const int*, int*);            \
  void p##gesvd_(const char*, const char*, const int*, const int*, T*, const int*, R*, T*, const int*, T*,        \
                 const int*, T*, const int*, R*, int*);                                                           \
  void p##heevd_(const char*, const char*, const int*, T*, const int*, R*, T*, const int*, R*, const int*, int*,  \
                 const int*, int*);
PLUSS_LAPACK_COMPLEX(std::complex<float>, float, c)
PLUSS_LAPACK_COMPLEX(std::complex<double>, double, z)
#undef PLUSS_LAPACK_COMPLEX
}
#endif

namespace pluss::codem::native::cuda::solvers {
namespace {

using C32 = std::complex<float>;
using C64 = std::complex<double>;
template <class T> struct RealOf { using type = T; };
template <class T> struct RealOf<std::complex<T>> { using type = T; };
template <class T> using Real = typename RealOf<T>::type;
template <class T> inline constexpr bool is_complex_v = !std::is_same_v<Real<T>, T>;
template <class T> constexpr ScalarType dtype_of() {
  if constexpr (std::is_same_v<T, float>) return ScalarType::Float32;
  else if constexpr (std::is_same_v<T, double>) return ScalarType::Float64;
  else if constexpr (std::is_same_v<T, C32>) return ScalarType::Complex64;
  else return ScalarType::Complex128;
}
ScalarType real_dtype_(ScalarType t) {
  if (t == ScalarType::Complex64) return ScalarType::Float32;
  if (t == ScalarType::Complex128) return ScalarType::Float64;
  return t;
}

// ---- the library calls: column-major device arrays, `info` != 0 means the factorization failed ----

#if defined(PLUSS_SOLVERS_EMULATED)

bool library_ready_() { return true; }

#define PLUSS_PICK(name) \
  [] {                   \
    if constexpr (std::is_same_v<T, float>) return &s##name; \
    else if constexpr (std::is_same_v<T, double>) return &d##name; \
    else if constexpr (std::is_same_v<T, C32>) return &c##name; \
    else return &z##name;                                    \
  }()
#define PLUSS_PICK_CX(real_name, cx_name) \
  [] {                                    \
    if constexpr (std::is_same_v<T, float>) return &s##real_name; \
    else if constexpr (std::is_same_v<T, double>) return &d##real_name; \
    else if constexpr (std::is_same_v<T, C32>) return &c##cx_name; \
    else return &z##cx_name;                                      \
  }()

template <class T>
int potrf_(bool upper, int n, T* a) {
  const char uplo = upper ? 'U' : 'L';
  int info = 0;
  PLUSS_PICK(potrf_)(&uplo, &n, a, &n, &info);
  return info;
}
template <class T>
int potrs_(bool upper, int n, int nrhs, const T* a, T* b) {
  const char uplo = upper ? 'U' : 'L';
  int info = 0;
  PLUSS_PICK(potrs_)(&uplo, &n, &nrhs, a, &n, b, &n, &info);
  return info;
}
template <class T>
int getrf_(int n, T* a, int* pivots) {
  int info = 0;
  PLUSS_PICK(getrf_)(&n, &n, a, &n, pivots, &info);
  return info;
}
template <class T>
int getrs_(int n, int nrhs, const T* a, const int* pivots, T* b) {
  const char trans = 'N';
  int info = 0;
  PLUSS_PICK(getrs_)(&trans, &n, &nrhs, a, &n, pivots, b, &n, &info);
  return info;
}
template <class T>
void trsm_(bool upper, bool unit, int n, int nrhs, const T* a, T* b) {
  const char side = 'L', uplo = upper ? 'U' : 'L', trans = 'N', diag = unit ? 'U' : 'N';
  const T one = T(1);
  PLUSS_PICK(trsm_)(&side, &uplo, &trans, &diag, &n, &nrhs, &one, a, &n, b, &n);
}
template <class T>
int geqrf_(int m, int n, T* a, T* tau) {
  std::vector<T> work(static_cast<std::size_t>(std::max(1, n) * 64));
  const int size = static_cast<int>(work.size());
  int info = 0;
  PLUSS_PICK(geqrf_)(&m, &n, a, &m, tau, work.data(), &size, &info);
  return info;
}
template <class T>
int orgqr_(int m, int n, int k, T* a, const T* tau) {
  std::vector<T> work(static_cast<std::size_t>(std::max(1, n) * 64));
  const int size = static_cast<int>(work.size());
  int info = 0;
  PLUSS_PICK_CX(orgqr_, ungqr_)(&m, &n, &k, a, &m, tau, work.data(), &size, &info);
  return info;
}
// m >= n
template <class T>
int gesvd_(bool full, int m, int n, T* a, Real<T>* s, T* u, T* vt) {
  const char job = full ? 'A' : 'S';
  const int ldvt = n, size = std::max(1, 8 * m);
  std::vector<T> work(static_cast<std::size_t>(size));
  int info = 0;
  if constexpr (is_complex_v<T>) {
    std::vector<Real<T>> rwork(static_cast<std::size_t>(std::max(1, 5 * n)));
    PLUSS_PICK(gesvd_)(&job, &job, &m, &n, a, &m, s, u, &m, vt, &ldvt, work.data(), &size, rwork.data(), &info);
  } else {
    PLUSS_PICK(gesvd_)(&job, &job, &m, &n, a, &m, s, u, &m, vt, &ldvt, work.data(), &size, &info);
  }
  return info;
}
template <class T>
int syevd_(bool upper, int n, T* a, Real<T>* w) {
  const char job = 'V', uplo = upper ? 'U' : 'L';
  const int size = 1 + 6 * n + 2 * n * n, isize = 3 + 5 * n;
  std::vector<T> work(static_cast<std::size_t>(size));
  std::vector<int> iwork(static_cast<std::size_t>(isize));
  int info = 0;
  if constexpr (is_complex_v<T>) {
    const int rsize = 1 + 5 * n + 2 * n * n;
    std::vector<Real<T>> rwork(static_cast<std::size_t>(rsize));
    PLUSS_PICK_CX(syevd_, heevd_)(&job, &uplo, &n, a, &n, w, work.data(), &size, rwork.data(), &rsize, iwork.data(),
                                  &isize, &info);
  } else {
    PLUSS_PICK_CX(syevd_, heevd_)(&job, &uplo, &n, a, &n, w, work.data(), &size, iwork.data(), &isize, &info);
  }
  return info;
}
#undef PLUSS_PICK
#undef PLUSS_PICK_CX

#elif defined(PLUSS_SOLVERS_CUSOLVER)

// The names are macros in some CUDA versions (cublasCreate is cublasCreate_v2), so they are expanded before dlsym.
#define PLUSS_TEXT_(x) #x
#define PLUSS_TEXT(x) PLUSS_TEXT_(x)

void* open_(std::initializer_list<const char*> names) {
  for (const char* name : names) {
    if (void* library = dlopen(name, RTLD_LAZY | RTLD_LOCAL)) return library;
  }
  return nullptr;
}
void* cusolver_() {
  static void* library = open_({"libcusolver.so.12", "libcusolver.so.11", "libcusolver.so.10", "libcusolver.so"});
  return library;
}
void* cublas_() {
  static void* library = open_({"libcublas.so.13", "libcublas.so.12", "libcublas.so.11", "libcublas.so"});
  return library;
}

template <class Fn>
Fn* symbol_(void* library, const char* name) {
  void* found = library ? dlsym(library, name) : nullptr;
  PLUSS_CHECK(found != nullptr, std::string("CUDA linear algebra: missing ") + name);
  return reinterpret_cast<Fn*>(found);
}
#define PLUSS_SOLVER(fn) symbol_<std::remove_pointer_t<decltype(&fn)>>(cusolver_(), PLUSS_TEXT(fn))
#define PLUSS_BLAS(fn) symbol_<std::remove_pointer_t<decltype(&fn)>>(cublas_(), PLUSS_TEXT(fn))
#define PLUSS_PICK_SOLVER(name)                                                      \
  [] {                                                                               \
    if constexpr (std::is_same_v<T, float>) return PLUSS_SOLVER(cusolverDnS##name);  \
    else if constexpr (std::is_same_v<T, double>) return PLUSS_SOLVER(cusolverDnD##name); \
    else if constexpr (std::is_same_v<T, C32>) return PLUSS_SOLVER(cusolverDnC##name);    \
    else return PLUSS_SOLVER(cusolverDnZ##name);                                          \
  }()
// For the routines whose complex name differs (orgqr/ungqr, syevd/heevd).
#define PLUSS_PICK_SOLVER_CX(real_name, cx_name)                                          \
  [] {                                                                                    \
    if constexpr (std::is_same_v<T, float>) return PLUSS_SOLVER(cusolverDnS##real_name);  \
    else if constexpr (std::is_same_v<T, double>) return PLUSS_SOLVER(cusolverDnD##real_name); \
    else if constexpr (std::is_same_v<T, C32>) return PLUSS_SOLVER(cusolverDnC##cx_name);  \
    else return PLUSS_SOLVER(cusolverDnZ##cx_name);                                        \
  }()

// The library's own element types for ours.
template <class T> struct DeviceOf { using type = T; };
template <> struct DeviceOf<C32> { using type = cuComplex; };
template <> struct DeviceOf<C64> { using type = cuDoubleComplex; };
template <class T>
auto dev(T* p) {
  using D = typename DeviceOf<std::remove_const_t<T>>::type;
  using Out = std::conditional_t<std::is_const_v<T>, const D*, D*>;
  return reinterpret_cast<Out>(p);
}

bool library_ready_() { return cusolver_() != nullptr && cublas_() != nullptr; }

// One handle per thread and device: a handle is bound to the device it was created on.
cusolverDnHandle_t handle_() {
  thread_local std::map<int, cusolverDnHandle_t> handles;
  const int device = current_device();
  auto found = handles.find(device);
  if (found == handles.end()) {
    cusolverDnHandle_t made = nullptr;
    PLUSS_CHECK(PLUSS_SOLVER(cusolverDnCreate)(&made) == CUSOLVER_STATUS_SUCCESS, "CUDA linear algebra: no cuSOLVER handle");
    found = handles.emplace(device, made).first;
  }
  return found->second;
}
cublasHandle_t blas_handle_() {
  thread_local std::map<int, cublasHandle_t> handles;
  const int device = current_device();
  auto found = handles.find(device);
  if (found == handles.end()) {
    cublasHandle_t made = nullptr;
    PLUSS_CHECK(PLUSS_BLAS(cublasCreate)(&made) == CUBLAS_STATUS_SUCCESS, "CUDA linear algebra: no cuBLAS handle");
    found = handles.emplace(device, made).first;
  }
  return found->second;
}

void ok_(cusolverStatus_t status, const char* what) {
  PLUSS_CHECK(status == CUSOLVER_STATUS_SUCCESS,
              std::string("CUDA linear algebra: ") + what + " failed with status " + std::to_string(static_cast<int>(status)));
}

// Device scratch for one call: the workspace and the solver's info word.
template <class T>
struct Scratch {
  Series work, info;
  explicit Scratch(int size = 1)
      : work(pluss::codem::factory::empty({std::max(size, 1)}, dtype_of<T>(), Platform::CUDA)),
        info(pluss::codem::factory::zeros({1}, ScalarType::Int32, Platform::CUDA)) {}
  T* at() { return reinterpret_cast<T*>(work.device_data()); }
  int* word() { return reinterpret_cast<int*>(info.device_data()); }
  int result() {
    synchronize();
    int value = 0;
    PLUSS_CHECK(copy_device_to_host(&value, word(), sizeof(value)), "CUDA linear algebra: copy failed");
    return value;
  }
};

cublasFillMode_t fill_(bool upper) { return upper ? CUBLAS_FILL_MODE_UPPER : CUBLAS_FILL_MODE_LOWER; }

template <class T>
int potrf_(bool upper, int n, T* a) {
  int size = 0;
  ok_(PLUSS_PICK_SOLVER(potrf_bufferSize)(handle_(), fill_(upper), n, dev(a), n, &size), "potrf_bufferSize");
  Scratch<T> scratch(size);
  ok_(PLUSS_PICK_SOLVER(potrf)(handle_(), fill_(upper), n, dev(a), n, dev(scratch.at()), size, scratch.word()), "potrf");
  return scratch.result();
}
template <class T>
int potrs_(bool upper, int n, int nrhs, const T* a, T* b) {
  Scratch<T> scratch;
  ok_(PLUSS_PICK_SOLVER(potrs)(handle_(), fill_(upper), n, nrhs, dev(const_cast<T*>(a)), n, dev(b), n, scratch.word()), "potrs");
  return scratch.result();
}
template <class T>
int getrf_(int n, T* a, int* pivots) {
  int size = 0;
  ok_(PLUSS_PICK_SOLVER(getrf_bufferSize)(handle_(), n, n, dev(a), n, &size), "getrf_bufferSize");
  Scratch<T> scratch(size);
  ok_(PLUSS_PICK_SOLVER(getrf)(handle_(), n, n, dev(a), n, dev(scratch.at()), pivots, scratch.word()), "getrf");
  return scratch.result();
}
template <class T>
int getrs_(int n, int nrhs, const T* a, const int* pivots, T* b) {
  Scratch<T> scratch;
  ok_(PLUSS_PICK_SOLVER(getrs)(handle_(), CUBLAS_OP_N, n, nrhs, dev(const_cast<T*>(a)), n, const_cast<int*>(pivots),
                               dev(b), n, scratch.word()),
      "getrs");
  return scratch.result();
}
template <class T>
void trsm_(bool upper, bool unit, int n, int nrhs, const T* a, T* b) {
  const T one = T(1);
  const auto trsm = [] {
    if constexpr (std::is_same_v<T, float>) return PLUSS_BLAS(cublasStrsm);
    else if constexpr (std::is_same_v<T, double>) return PLUSS_BLAS(cublasDtrsm);
    else if constexpr (std::is_same_v<T, C32>) return PLUSS_BLAS(cublasCtrsm);
    else return PLUSS_BLAS(cublasZtrsm);
  }();
  const cublasStatus_t status =
      trsm(blas_handle_(), CUBLAS_SIDE_LEFT, fill_(upper), CUBLAS_OP_N, unit ? CUBLAS_DIAG_UNIT : CUBLAS_DIAG_NON_UNIT,
           n, nrhs, dev(&one), dev(const_cast<T*>(a)), n, dev(b), n);
  PLUSS_CHECK(status == CUBLAS_STATUS_SUCCESS, "CUDA linear algebra: trsm failed");
}
template <class T>
int geqrf_(int m, int n, T* a, T* tau) {
  int size = 0;
  ok_(PLUSS_PICK_SOLVER(geqrf_bufferSize)(handle_(), m, n, dev(a), m, &size), "geqrf_bufferSize");
  Scratch<T> scratch(size);
  ok_(PLUSS_PICK_SOLVER(geqrf)(handle_(), m, n, dev(a), m, dev(tau), dev(scratch.at()), size, scratch.word()), "geqrf");
  return scratch.result();
}
template <class T>
int orgqr_(int m, int n, int k, T* a, const T* tau) {
  int size = 0;
  ok_(PLUSS_PICK_SOLVER_CX(orgqr_bufferSize, ungqr_bufferSize)(handle_(), m, n, k, dev(a), m, dev(tau), &size),
      "orgqr_bufferSize");
  Scratch<T> scratch(size);
  ok_(PLUSS_PICK_SOLVER_CX(orgqr, ungqr)(handle_(), m, n, k, dev(a), m, dev(tau), dev(scratch.at()), size,
                                          scratch.word()),
      "orgqr");
  return scratch.result();
}
// m >= n
template <class T>
int gesvd_(bool full, int m, int n, T* a, Real<T>* s, T* u, T* vt) {
  int size = 0;
  ok_(PLUSS_PICK_SOLVER(gesvd_bufferSize)(handle_(), m, n, &size), "gesvd_bufferSize");
  Scratch<T> scratch(size);
  const signed char job = full ? 'A' : 'S';
  ok_(PLUSS_PICK_SOLVER(gesvd)(handle_(), job, job, m, n, dev(a), m, s, dev(u), m, dev(vt), n, dev(scratch.at()), size,
                               static_cast<Real<T>*>(nullptr), scratch.word()),
      "gesvd");
  return scratch.result();
}
template <class T>
int syevd_(bool upper, int n, T* a, Real<T>* w) {
  int size = 0;
  ok_(PLUSS_PICK_SOLVER_CX(syevd_bufferSize, heevd_bufferSize)(handle_(), CUSOLVER_EIG_MODE_VECTOR, fill_(upper), n,
                                                                dev(a), n, w, &size),
      "syevd_bufferSize");
  Scratch<T> scratch(size);
  ok_(PLUSS_PICK_SOLVER_CX(syevd, heevd)(handle_(), CUSOLVER_EIG_MODE_VECTOR, fill_(upper), n, dev(a), n, w,
                                          dev(scratch.at()), size, scratch.word()),
      "syevd");
  return scratch.result();
}

#else

bool library_ready_() { return false; }
template <class T> int potrf_(bool, int, T*) { PLUSS_FAIL("CUDA linear algebra is not built"); }
template <class T> int potrs_(bool, int, int, const T*, T*) { PLUSS_FAIL("CUDA linear algebra is not built"); }
template <class T> int getrf_(int, T*, int*) { PLUSS_FAIL("CUDA linear algebra is not built"); }
template <class T> int getrs_(int, int, const T*, const int*, T*) { PLUSS_FAIL("CUDA linear algebra is not built"); }
template <class T> void trsm_(bool, bool, int, int, const T*, T*) { PLUSS_FAIL("CUDA linear algebra is not built"); }
template <class T> int geqrf_(int, int, T*, T*) { PLUSS_FAIL("CUDA linear algebra is not built"); }
template <class T> int orgqr_(int, int, int, T*, const T*) { PLUSS_FAIL("CUDA linear algebra is not built"); }
template <class T> int gesvd_(bool, int, int, T*, Real<T>*, T*, T*) { PLUSS_FAIL("CUDA linear algebra is not built"); }
template <class T> int syevd_(bool, int, T*, Real<T>*) { PLUSS_FAIL("CUDA linear algebra is not built"); }

#endif

// ---- Series in, Series out ----

ScalarType solved_in_(const Series& a) {
  const ScalarType t = a.scalar_type();
  if (t == ScalarType::Complex64 || t == ScalarType::Complex128) return t;
  return t == ScalarType::Float64 ? ScalarType::Float64 : ScalarType::Float32;
}

// A fresh device array holding `a` [rows, cols] column by column (the layout the libraries work in).
Series columns_(const Series& a, ScalarType dtype) {
  Series out = pluss::codem::factory::empty({a.sizes()[1], a.sizes()[0]}, dtype, Platform::CUDA);
  out.copy_(a.detach().to(dtype).transpose(0, 1));
  return out;
}
// The row-major matrix held column by column in `a`.
Series rows_(const Series& a) { return a.transpose(0, 1).contiguous(); }

template <class T>
T* at_(const Series& s) { return reinterpret_cast<T*>(s.device_data()); }

template <class Fn>
auto typed_(ScalarType dtype, Fn&& fn) {
  if (dtype == ScalarType::Float64) return fn(double{});
  if (dtype == ScalarType::Complex64) return fn(C32{});
  if (dtype == ScalarType::Complex128) return fn(C64{});
  return fn(float{});
}

int extent_(const Series& a, int dim) { return static_cast<int>(a.sizes()[static_cast<std::size_t>(dim)]); }

void require_square_(const Series& a, const char* op) {
  PLUSS_CHECK(a.dim() == 2 && a.sizes()[0] == a.sizes()[1], std::string(op) + ": expected a square matrix");
}

// The right-hand side as columns, remembering whether it was a vector.
Series rhs_(const Series& a, const Series& b, ScalarType dtype, const char* op) {
  PLUSS_CHECK((b.dim() == 1 || b.dim() == 2) && b.sizes()[0] == a.sizes()[0], std::string(op) + ": rhs mismatch");
  return columns_(b.dim() == 1 ? b.reshape({b.sizes()[0], 1}) : b, dtype);
}
Series solution_(const Series& x, const Series& b) {
  Series out = rows_(x);
  return b.dim() == 1 ? out.reshape({b.sizes()[0]}) : out;
}

struct Lu {
  Series factors;  // column by column
  Series pivots;   // int32, 1-based
  int info = 0;
};

Lu lu_(const Series& a) {
  Lu lu;
  const ScalarType dtype = solved_in_(a);
  const int n = extent_(a, 0);
  lu.factors = columns_(a, dtype);
  lu.pivots = pluss::codem::factory::zeros({n}, ScalarType::Int32, Platform::CUDA);
  lu.info = typed_(dtype, [&](auto tag) {
    using T = decltype(tag);
    return getrf_<T>(n, at_<T>(lu.factors), at_<int>(lu.pivots));
  });
  PLUSS_CHECK(lu.info >= 0, "CUDA linear algebra: getrf was given a bad argument");
  return lu;
}

// The diagonal of the LU factors and the sign of the row exchanges, on the device.
std::pair<Series, Series> lu_diagonal_(const Lu& lu, int n) {
  const Series order = pluss::codem::factory::arange(1, n + 1, 1, ScalarType::Int32, Platform::CUDA);
  const Series swaps = lu.pivots.ne(order).to(ScalarType::Int64).sum();
  // 1 for an even number of exchanges, -1 for an odd one.
  const Series count = swaps.to(real_dtype_(lu.factors.scalar_type()));
  const Series sign = count.mul(0.5).floor().mul(4.0).sub(count.mul(2.0)).add(1.0).to(lu.factors.scalar_type());
  return {lu.factors.diagonal(), sign};
}

// The product of the entries of `d` and its unit-modulus part. A complex vector is multiplied pairwise, halving it each
// time (an odd one out waits and joins at the end), since the device has no complex product reduction.
std::pair<Series, Series> diagonal_product_(const Series& d) {
  if (d.abs().scalar_type() == d.scalar_type()) return {d.prod(), d.sign().prod()};
  Series level = d;
  std::vector<Series> waiting;
  while (level.numel() > 1) {
    const std::int64_t n = level.numel(), half = n / 2;
    if (n % 2 == 1) waiting.push_back(level.slice(0, n - 1, n).reshape({}));
    const Series pairs = level.slice(0, 0, 2 * half).reshape({half, 2});
    level = pairs.select(1, 0).mul(pairs.select(1, 1));
  }
  Series whole = level.reshape({});
  for (const Series& w : waiting) whole = whole.mul(w);
  return {whole, whole.div(whole.abs().to(whole.scalar_type()))};
}

} // namespace

bool take(const Series& a) {
  if (!a.defined() || a.platform() != Platform::CUDA || a.dim() != 2 || a.numel() == 0) return false;
  const ScalarType t = a.scalar_type();
  const bool supported = t == ScalarType::Float32 || t == ScalarType::Float64 || t == ScalarType::Float16 ||
      t == ScalarType::BFloat16 || t == ScalarType::Complex64 || t == ScalarType::Complex128;
  return supported && native_linalg_enabled() && library_ready_();
}

Series cholesky(const Series& a, bool upper) {
  require_square_(a, "cholesky");
  const ScalarType dtype = solved_in_(a);
  const int n = extent_(a, 0);
  Series factor = columns_(a, dtype);
  const int info = typed_(dtype, [&](auto tag) {
    using T = decltype(tag);
    return potrf_<T>(upper, n, at_<T>(factor));
  });
  PLUSS_CHECK(info == 0, "subsp::linearalg::cholesky: the matrix is not positive definite");
  const Series full = rows_(factor);
  return (upper ? full.triu() : full.tril()).contiguous();
}

Series solve(const Series& a, const Series& b) {
  require_square_(a, "lu_solve");
  const ScalarType dtype = solved_in_(a);
  const Lu lu = lu_(a);
  PLUSS_CHECK(lu.info == 0, "subsp::linearalg::lu_solve: the matrix is singular");
  Series x = rhs_(a, b, dtype, "lu_solve");
  typed_(dtype, [&](auto tag) {
    using T = decltype(tag);
    return getrs_<T>(extent_(a, 0), extent_(x, 0), at_<T>(lu.factors), at_<int>(lu.pivots), at_<T>(x));
  });
  return solution_(x, b);
}

Series cholesky_solve(const Series& factor, const Series& b, bool upper) {
  require_square_(factor, "cholesky_solve");
  const ScalarType dtype = solved_in_(factor);
  const Series f = columns_(factor, dtype);
  Series x = rhs_(factor, b, dtype, "cholesky_solve");
  const int info = typed_(dtype, [&](auto tag) {
    using T = decltype(tag);
    return potrs_<T>(upper, extent_(factor, 0), extent_(x, 0), at_<T>(f), at_<T>(x));
  });
  PLUSS_CHECK(info == 0, "subsp::linearalg::cholesky_solve: potrs failed");
  return solution_(x, b);
}

Series triangular_solve(const Series& a, const Series& b, bool upper, bool unit) {
  require_square_(a, "triangular_solve");
  const ScalarType dtype = solved_in_(a);
  const Series f = columns_(a, dtype);
  Series x = rhs_(a, b, dtype, "triangular_solve");
  typed_(dtype, [&](auto tag) {
    using T = decltype(tag);
    trsm_<T>(upper, unit, extent_(a, 0), extent_(x, 0), at_<T>(f), at_<T>(x));
    return 0;
  });
  return solution_(x, b);
}

Series inverse(const Series& a) {
  require_square_(a, "inverse");
  const Series identity = pluss::codem::factory::eye(a.sizes()[0], a.sizes()[0], real_dtype_(solved_in_(a)))
                              .to(Platform::CUDA).to(solved_in_(a)).contiguous();
  const Lu lu = lu_(a);
  PLUSS_CHECK(lu.info == 0, "subsp::linearalg::inverse: the matrix is singular");
  Series x = rhs_(a, identity, solved_in_(a), "inverse");
  typed_(solved_in_(a), [&](auto tag) {
    using T = decltype(tag);
    return getrs_<T>(extent_(a, 0), extent_(x, 0), at_<T>(lu.factors), at_<int>(lu.pivots), at_<T>(x));
  });
  return rows_(x);
}

Series det(const Series& a) {
  require_square_(a, "det");
  const Lu lu = lu_(a);
  const auto [diagonal, sign] = lu_diagonal_(lu, extent_(a, 0));
  return diagonal_product_(diagonal).first.mul(sign);
}

// log det: the logarithm of the determinant, which for a complex matrix is log |det| + i arg det.
Series logdet(const Series& a) {
  const Series d = det(a);
  if (d.abs().scalar_type() == d.scalar_type()) return d.log();
  return pluss::codem::ops_internal::complex_from_parts(d.abs().log(), d.angle(), d.scalar_type());
}

Series slogdet(const Series& a) {
  require_square_(a, "slogdet");
  const Lu lu = lu_(a);
  const auto [diagonal, sign] = lu_diagonal_(lu, extent_(a, 0));
  const Series magnitude = diagonal.abs();
  const Series all_signs = diagonal_product_(diagonal).second.mul(sign);
  const Series log_abs = magnitude.log().sum();
  Series out = pluss::codem::factory::empty({2}, all_signs.scalar_type(), Platform::CUDA);
  out.slice(0, 0, 1).copy_(all_signs.reshape({1}));
  out.slice(0, 1, 2).copy_(log_abs.to(all_signs.scalar_type()).reshape({1}));
  return out;
}

std::pair<Series, Series> qr(const Series& a, bool reduced) {
  PLUSS_CHECK(a.dim() == 2, "qr: expected a matrix");
  const ScalarType dtype = solved_in_(a);
  const int m = extent_(a, 0), n = extent_(a, 1), k = std::min(m, n);
  const int q_cols = reduced ? k : m;
  Series factored = columns_(a, dtype);
  Series tau = pluss::codem::factory::zeros({k}, dtype, Platform::CUDA);
  // Room for all the columns Q will have; the reflectors sit in the first k.
  Series q = pluss::codem::factory::zeros({std::max(q_cols, k), m}, dtype, Platform::CUDA);
  const Series upper = typed_(dtype, [&](auto tag) {
    using T = decltype(tag);
    PLUSS_CHECK(geqrf_<T>(m, n, at_<T>(factored), at_<T>(tau)) == 0, "subsp::linearalg::qr: geqrf failed");
    Series r = rows_(factored).slice(0, 0, reduced ? k : m).triu().contiguous();
    q.slice(0, 0, k).copy_(factored.slice(0, 0, k));
    PLUSS_CHECK(orgqr_<T>(m, q_cols, k, at_<T>(q), at_<T>(tau)) == 0, "subsp::linearalg::qr: orgqr failed");
    return r;
  });
  return {rows_(q.slice(0, 0, q_cols).contiguous()), upper};
}

Svd svd(const Series& a, bool full_matrices) {
  PLUSS_CHECK(a.dim() == 2, "svd: expected a matrix");
  // gesvd wants at least as many rows as columns; a wide matrix is decomposed through its transpose.
  if (a.sizes()[0] < a.sizes()[1]) {
    const Svd t = svd(a.detach().transpose(0, 1).contiguous(), full_matrices);
    return Svd{t.vh.transpose(0, 1).contiguous(), t.s, t.u.transpose(0, 1).contiguous()};
  }
  const ScalarType dtype = solved_in_(a);
  const int m = extent_(a, 0), n = extent_(a, 1);
  Series work = columns_(a, dtype);
  Series s = pluss::codem::factory::empty({n}, real_dtype_(dtype), Platform::CUDA);
  Series u = pluss::codem::factory::empty({full_matrices ? m : n, m}, dtype, Platform::CUDA);
  Series vt = pluss::codem::factory::empty({n, n}, dtype, Platform::CUDA);
  const int info = typed_(dtype, [&](auto tag) {
    using T = decltype(tag);
    return gesvd_<T>(full_matrices, m, n, at_<T>(work), at_<Real<T>>(s), at_<T>(u), at_<T>(vt));
  });
  PLUSS_CHECK(info == 0, "subsp::linearalg::svd: did not converge");
  return Svd{rows_(u), s, rows_(vt)};
}

std::pair<Series, Series> eigh(const Series& a, bool upper) {
  require_square_(a, "eigh");
  const ScalarType dtype = solved_in_(a);
  const int n = extent_(a, 0);
  Series vectors = columns_(a, dtype);
  Series values = pluss::codem::factory::empty({n}, real_dtype_(dtype), Platform::CUDA);
  const int info = typed_(dtype, [&](auto tag) {
    using T = decltype(tag);
    return syevd_<T>(upper, n, at_<T>(vectors), at_<Real<T>>(values));
  });
  PLUSS_CHECK(info == 0, "subsp::linearalg::eigh: did not converge");
  return {values, rows_(vectors)};
}

Series pinverse(const Series& a, double rcond) {
  PLUSS_CHECK(rcond >= 0.0, "subsp::linearalg::pinverse: rcond must be finite and non-negative");
  const Svd d = svd(a, false);
  const Series largest = d.s.slice(0, 0, 1);
  const Series kept = d.s.gt(largest.mul(rcond));
  const Series one = pluss::codem::factory::full({}, 1.0, d.s.scalar_type()).to(Platform::CUDA);
  const Series zero = pluss::codem::factory::full({}, 0.0, d.s.scalar_type()).to(Platform::CUDA);
  const Series inverted = one.div(d.s).where(kept, zero);
  // V S^+ U^H: the conjugate transposes of the factors (the same as the transposes for a real matrix).
  const Series v = d.vh.transpose(0, 1);
  const Series uh = d.u.transpose(0, 1);
  const bool complex_input = d.vh.scalar_type() != d.s.scalar_type();
  return (complex_input ? v.conj() : v).mul(inverted.reshape({1, inverted.numel()}))
      .matmul(complex_input ? uh.conj() : uh);
}

} // namespace pluss::codem::native::cuda::solvers
