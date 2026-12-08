#include "CodeM/core/Series.h"  // before the slim declaration the header below uses

#include "CodeM/native/cuda/Solvers.h"

#include "CodeM/core/Errors.h"
#include "CodeM/core/Storage.h"
#include "CodeM/native/cuda/CUDARuntime.h"
#include "CodeM/native/cuda/LinalgOps.h"

#include <algorithm>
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
}
#endif

namespace pluss::codem::native::cuda::solvers {
namespace {

// ---- the library calls: column-major device arrays, `info` != 0 means the factorization failed ----

#if defined(PLUSS_SOLVERS_EMULATED)

bool library_ready_() { return true; }

#define PLUSS_PICK(name) \
  [] {                   \
    if constexpr (std::is_same_v<T, float>) return &s##name; \
    else return &d##name;                                    \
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
  const T one = 1;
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
  PLUSS_PICK(orgqr_)(&m, &n, &k, a, &m, tau, work.data(), &size, &info);
  return info;
}
// m >= n
template <class T>
int gesvd_(bool full, int m, int n, T* a, T* s, T* u, T* vt) {
  const char job = full ? 'A' : 'S';
  const int ldvt = n, size = std::max(1, 8 * m);
  std::vector<T> work(static_cast<std::size_t>(size));
  int info = 0;
  PLUSS_PICK(gesvd_)(&job, &job, &m, &n, a, &m, s, u, &m, vt, &ldvt, work.data(), &size, &info);
  return info;
}
template <class T>
int syevd_(bool upper, int n, T* a, T* w) {
  const char job = 'V', uplo = upper ? 'U' : 'L';
  const int size = 1 + 6 * n + 2 * n * n, isize = 3 + 5 * n;
  std::vector<T> work(static_cast<std::size_t>(size));
  std::vector<int> iwork(static_cast<std::size_t>(isize));
  int info = 0;
  PLUSS_PICK(syevd_)(&job, &uplo, &n, a, &n, w, work.data(), &size, iwork.data(), &isize, &info);
  return info;
}
#undef PLUSS_PICK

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
#define PLUSS_PICK_SOLVER(name)                                          \
  [] {                                                                   \
    if constexpr (std::is_same_v<T, float>) return PLUSS_SOLVER(cusolverDnS##name); \
    else return PLUSS_SOLVER(cusolverDnD##name);                                    \
  }()

bool library_ready_() { return cusolver_() != nullptr && cublas_() != nullptr; }

cusolverDnHandle_t handle_() {
  thread_local cusolverDnHandle_t handle = [] {
    cusolverDnHandle_t made = nullptr;
    PLUSS_CHECK(PLUSS_SOLVER(cusolverDnCreate)(&made) == CUSOLVER_STATUS_SUCCESS, "CUDA linear algebra: no cuSOLVER handle");
    return made;
  }();
  return handle;
}
cublasHandle_t blas_handle_() {
  thread_local cublasHandle_t handle = [] {
    cublasHandle_t made = nullptr;
    PLUSS_CHECK(PLUSS_BLAS(cublasCreate)(&made) == CUBLAS_STATUS_SUCCESS, "CUDA linear algebra: no cuBLAS handle");
    return made;
  }();
  return handle;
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
      : work(pluss::codem::factory::empty({std::max(size, 1)},
                                          std::is_same_v<T, float> ? ScalarType::Float32 : ScalarType::Float64,
                                          Platform::CUDA)),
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
  ok_(PLUSS_PICK_SOLVER(potrf_bufferSize)(handle_(), fill_(upper), n, a, n, &size), "potrf_bufferSize");
  Scratch<T> scratch(size);
  ok_(PLUSS_PICK_SOLVER(potrf)(handle_(), fill_(upper), n, a, n, scratch.at(), size, scratch.word()), "potrf");
  return scratch.result();
}
template <class T>
int potrs_(bool upper, int n, int nrhs, const T* a, T* b) {
  Scratch<T> scratch;
  ok_(PLUSS_PICK_SOLVER(potrs)(handle_(), fill_(upper), n, nrhs, const_cast<T*>(a), n, b, n, scratch.word()), "potrs");
  return scratch.result();
}
template <class T>
int getrf_(int n, T* a, int* pivots) {
  int size = 0;
  ok_(PLUSS_PICK_SOLVER(getrf_bufferSize)(handle_(), n, n, a, n, &size), "getrf_bufferSize");
  Scratch<T> scratch(size);
  ok_(PLUSS_PICK_SOLVER(getrf)(handle_(), n, n, a, n, scratch.at(), pivots, scratch.word()), "getrf");
  return scratch.result();
}
template <class T>
int getrs_(int n, int nrhs, const T* a, const int* pivots, T* b) {
  Scratch<T> scratch;
  ok_(PLUSS_PICK_SOLVER(getrs)(handle_(), CUBLAS_OP_N, n, nrhs, const_cast<T*>(a), n, const_cast<int*>(pivots), b, n,
                               scratch.word()),
      "getrs");
  return scratch.result();
}
template <class T>
void trsm_(bool upper, bool unit, int n, int nrhs, const T* a, T* b) {
  const T one = 1;
  const auto trsm = [] {
    if constexpr (std::is_same_v<T, float>) return PLUSS_BLAS(cublasStrsm);
    else return PLUSS_BLAS(cublasDtrsm);
  }();
  const cublasStatus_t status =
      trsm(blas_handle_(), CUBLAS_SIDE_LEFT, fill_(upper), CUBLAS_OP_N, unit ? CUBLAS_DIAG_UNIT : CUBLAS_DIAG_NON_UNIT,
           n, nrhs, &one, const_cast<T*>(a), n, b, n);
  PLUSS_CHECK(status == CUBLAS_STATUS_SUCCESS, "CUDA linear algebra: trsm failed");
}
template <class T>
int geqrf_(int m, int n, T* a, T* tau) {
  int size = 0;
  ok_(PLUSS_PICK_SOLVER(geqrf_bufferSize)(handle_(), m, n, a, m, &size), "geqrf_bufferSize");
  Scratch<T> scratch(size);
  ok_(PLUSS_PICK_SOLVER(geqrf)(handle_(), m, n, a, m, tau, scratch.at(), size, scratch.word()), "geqrf");
  return scratch.result();
}
template <class T>
int orgqr_(int m, int n, int k, T* a, const T* tau) {
  int size = 0;
  const auto query = [] {
    if constexpr (std::is_same_v<T, float>) return PLUSS_SOLVER(cusolverDnSorgqr_bufferSize);
    else return PLUSS_SOLVER(cusolverDnDorgqr_bufferSize);
  }();
  ok_(query(handle_(), m, n, k, a, m, tau, &size), "orgqr_bufferSize");
  Scratch<T> scratch(size);
  const auto orgqr = [] {
    if constexpr (std::is_same_v<T, float>) return PLUSS_SOLVER(cusolverDnSorgqr);
    else return PLUSS_SOLVER(cusolverDnDorgqr);
  }();
  ok_(orgqr(handle_(), m, n, k, a, m, tau, scratch.at(), size, scratch.word()), "orgqr");
  return scratch.result();
}
// m >= n
template <class T>
int gesvd_(bool full, int m, int n, T* a, T* s, T* u, T* vt) {
  int size = 0;
  ok_(PLUSS_PICK_SOLVER(gesvd_bufferSize)(handle_(), m, n, &size), "gesvd_bufferSize");
  Scratch<T> scratch(size);
  const signed char job = full ? 'A' : 'S';
  ok_(PLUSS_PICK_SOLVER(gesvd)(handle_(), job, job, m, n, a, m, s, u, m, vt, n, scratch.at(), size, nullptr,
                               scratch.word()),
      "gesvd");
  return scratch.result();
}
template <class T>
int syevd_(bool upper, int n, T* a, T* w) {
  int size = 0;
  ok_(PLUSS_PICK_SOLVER(syevd_bufferSize)(handle_(), CUSOLVER_EIG_MODE_VECTOR, fill_(upper), n, a, n, w, &size),
      "syevd_bufferSize");
  Scratch<T> scratch(size);
  ok_(PLUSS_PICK_SOLVER(syevd)(handle_(), CUSOLVER_EIG_MODE_VECTOR, fill_(upper), n, a, n, w, scratch.at(), size,
                               scratch.word()),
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
template <class T> int gesvd_(bool, int, int, T*, T*, T*, T*) { PLUSS_FAIL("CUDA linear algebra is not built"); }
template <class T> int syevd_(bool, int, T*, T*) { PLUSS_FAIL("CUDA linear algebra is not built"); }

#endif

// ---- Series in, Series out ----

ScalarType solved_in_(const Series& a) {
  return a.scalar_type() == ScalarType::Float64 ? ScalarType::Float64 : ScalarType::Float32;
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
  const Series count = swaps.to(lu.factors.scalar_type());
  const Series sign = count.mul(0.5).floor().mul(4.0).sub(count.mul(2.0)).add(1.0);
  return {lu.factors.diagonal(), sign};
}

} // namespace

bool take(const Series& a) {
  if (!a.defined() || a.platform() != Platform::CUDA || a.dim() != 2 || a.numel() == 0) return false;
  const ScalarType t = a.scalar_type();
  const bool real = t == ScalarType::Float32 || t == ScalarType::Float64 || t == ScalarType::Float16 ||
      t == ScalarType::BFloat16;
  return real && native_linalg_enabled() && library_ready_();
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
  const Series identity =
      pluss::codem::factory::eye(a.sizes()[0], a.sizes()[0], solved_in_(a)).to(Platform::CUDA).contiguous();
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
  return diagonal.prod().mul(sign);
}

Series slogdet(const Series& a) {
  require_square_(a, "slogdet");
  const Lu lu = lu_(a);
  const auto [diagonal, sign] = lu_diagonal_(lu, extent_(a, 0));
  const Series all_signs = diagonal.sign().prod().mul(sign);
  const Series log_abs = diagonal.abs().log().sum();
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
  Series s = pluss::codem::factory::empty({n}, dtype, Platform::CUDA);
  Series u = pluss::codem::factory::empty({full_matrices ? m : n, m}, dtype, Platform::CUDA);
  Series vt = pluss::codem::factory::empty({n, n}, dtype, Platform::CUDA);
  const int info = typed_(dtype, [&](auto tag) {
    using T = decltype(tag);
    return gesvd_<T>(full_matrices, m, n, at_<T>(work), at_<T>(s), at_<T>(u), at_<T>(vt));
  });
  PLUSS_CHECK(info == 0, "subsp::linearalg::svd: did not converge");
  return Svd{rows_(u), s, rows_(vt)};
}

std::pair<Series, Series> eigh(const Series& a, bool upper) {
  require_square_(a, "eigh");
  const ScalarType dtype = solved_in_(a);
  const int n = extent_(a, 0);
  Series vectors = columns_(a, dtype);
  Series values = pluss::codem::factory::empty({n}, dtype, Platform::CUDA);
  const int info = typed_(dtype, [&](auto tag) {
    using T = decltype(tag);
    return syevd_<T>(upper, n, at_<T>(vectors), at_<T>(values));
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
  return d.vh.transpose(0, 1).mul(inverted.reshape({1, inverted.numel()})).matmul(d.u.transpose(0, 1));
}

} // namespace pluss::codem::native::cuda::solvers
