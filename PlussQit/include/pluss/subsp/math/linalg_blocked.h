#pragma once

// Factorisations for the dense solvers, for builds whose LAPACK is OpenBLAS (Linux, Windows).
//
// The LAPACK routines of that library spend most of their time in narrow panels and wake every BLAS thread for each
// small step. The versions here split the matrix recursively (LU, Cholesky) or by wide panels (QR), so that
// almost all of the work is one large matrix product, triangular solve or rank-k update, which the BLAS runs at full
// speed. They give the same pivots and factors as the LAPACK routines, up to rounding.
//
// All matrices are column-major. Below `kSmall` rows the routine of the system LAPACK is called, and on macOS (whose
// LAPACK is already fast) every routine forwards to the system one.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "pluss/subsp/math/linalg_lapack.h"

#if PLUSS_LINALG_LAPACK && !defined(__APPLE__)
#define PLUSS_LINALG_BLOCKED 1
extern "C" {
void dgemm_(const char*, const char*, const int*, const int*, const int*, const double*, const double*, const int*,
            const double*, const int*, const double*, double*, const int*);
void dtrsm_(const char*, const char*, const char*, const char*, const int*, const int*, const double*, const double*,
            const int*, double*, const int*);
void dsyrk_(const char*, const char*, const int*, const int*, const double*, const double*, const int*, const double*,
            double*, const int*);
void dlaswp_(const int*, double*, const int*, const int*, const int*, const int*, const int*);
void dgetrf2_(const int*, const int*, double*, const int*, int*, int*);
void dpotrf2_(const char*, const int*, double*, const int*, int*);
void dgeqrt3_(const int*, const int*, double*, const int*, double*, const int*, int*);
void dtrmm_(const char*, const char*, const char*, const char*, const int*, const int*, const double*, const double*,
            const int*, double*, const int*);
}
// Defined by the library (CodeM/native/cpu/BlasGemm.cpp): ask the BLAS to use at most `threads` threads until the matching
// leave, whichever BLAS is linked (no effect when it has no thread setting or the program chose its own count).
extern "C" {
void pluss_blas_threads_enter(int threads);
void pluss_blas_threads_leave(int threads);
}
#else
#define PLUSS_LINALG_BLOCKED 0
#endif

#if PLUSS_LINALG_LAPACK
namespace pluss::subsp::math::linalg::detail {

// Which solver is asking for a thread count.
enum class Solver { Eigen, Qr, Lu, Inverse, Solve, Cholesky };

// BLAS threads that ran each solver fastest on a machine with 128 cores (the sweep behind these numbers is in
// Benchmarks/PlussQit/SERIES_LINALG_BENCHMARKING.md). The symmetric eigenvalue and singular value routines spend their
// time in matrix-vector steps that more threads only slow down; the factorisations gain from threads once the matrix is
// a few hundred wide. 0 leaves the count as it is. `size` is the larger side of the matrix.
inline int blas_threads_for_(Solver solver, std::int64_t size) {
  switch (solver) {
    case Solver::Eigen: return size < 256 ? 1 : 2;
    case Solver::Qr: return size < 256 ? 1 : (size < 1024 ? 2 : 4);
    case Solver::Lu: return size < 256 ? 1 : 4;
    case Solver::Inverse: return size < 256 ? 8 : 0;
    case Solver::Solve: return size < 256 ? 2 : 0;
    case Solver::Cholesky: return size < 1024 ? 4 : 16;
  }
  return 0;
}

// Lowers the BLAS thread count for the length of one solver call (see blas_threads_for_). Does nothing on macOS.
class BlasThreads {
 public:
  explicit BlasThreads(int threads) : threads_(threads) {
#if PLUSS_LINALG_BLOCKED
    pluss_blas_threads_enter(threads_);
#endif
  }
  ~BlasThreads() {
#if PLUSS_LINALG_BLOCKED
    pluss_blas_threads_leave(threads_);
#endif
  }
  BlasThreads(const BlasThreads&) = delete;
  BlasThreads& operator=(const BlasThreads&) = delete;

 private:
  int threads_;
};

#if PLUSS_LINALG_BLOCKED
inline constexpr int kSmall = 64;        // below this the system routine is called
inline constexpr int kLuLeaf = 32;       // columns an LU panel may have before it is split again
inline constexpr int kCholLeaf = 128;    // size at which Cholesky stops halving
inline constexpr int kQrPanel = 128;     // columns of one QR panel

// LU with partial pivoting of an m x n block, m >= n. Pivots are 1-based and relative to the block's first row.
inline int getrf_rec_(int m, int n, double* a, int lda, int* ipiv) {
  if (n <= kLuLeaf) {
    int info = 0;
    dgetrf2_(&m, &n, a, &lda, ipiv, &info);
    return info;
  }
  int n1 = (n / 2 + 7) / 8 * 8;
  if (n1 >= n) n1 = n / 2;
  const int n2 = n - n1;
  const int one_i = 1;
  const double one = 1.0, mone = -1.0;
  int info = getrf_rec_(m, n1, a, lda, ipiv);
  double* a12 = a + static_cast<std::size_t>(n1) * lda;
  dlaswp_(&n2, a12, &lda, &one_i, &n1, ipiv, &one_i);
  dtrsm_("L", "L", "N", "U", &n1, &n2, &one, a, &lda, a12, &lda);
  const int m2 = m - n1;
  if (m2 > 0) {
    double* a22 = a12 + n1;
    dgemm_("N", "N", &m2, &n2, &n1, &mone, a + n1, &lda, a12, &lda, &one, a22, &lda);
    const int info2 = getrf_rec_(m2, n2, a22, lda, ipiv + n1);
    if (info2 != 0 && info == 0) info = info2 + n1;
    const int kmax = std::min(m2, n2);
    for (int i = 0; i < kmax; ++i) ipiv[n1 + i] += n1;
    const int first = n1 + 1, last = n1 + kmax;
    dlaswp_(&n1, a, &lda, &first, &last, ipiv, &one_i);
  }
  return info;
}
#endif

// LU of a square n x n matrix. info > 0 is the first zero pivot, as in LAPACK.
inline int lu_factor_(int n, double* a, int lda, int* ipiv) {
#if PLUSS_LINALG_BLOCKED
  if (n >= kSmall) return getrf_rec_(n, n, a, lda, ipiv);
#endif
  int info = 0;
  dgetrf_(&n, &n, a, &lda, ipiv, &info);
  return info;
}

// Solves A X = B in place in B (n x nrhs) from the factors that lu_factor_ left.
inline void lu_solve_(int n, int nrhs, const double* lu, int lda, const int* ipiv, double* b, int ldb) {
#if PLUSS_LINALG_BLOCKED
  const int one_i = 1;
  const double one = 1.0;
  dlaswp_(&nrhs, b, &ldb, &one_i, &n, ipiv, &one_i);
  dtrsm_("L", "L", "N", "U", &n, &nrhs, &one, lu, &lda, b, &ldb);
  dtrsm_("L", "U", "N", "N", &n, &nrhs, &one, lu, &lda, b, &ldb);
#else
  int info = 0;
  char trans = 'N';
  dgetrs_(&trans, &n, &nrhs, lu, &lda, ipiv, b, &ldb, &info);
#endif
}

#if PLUSS_LINALG_BLOCKED
// Solves A X = B for row-major matrices without transposing any of them. `a` (n x n) is overwritten by its factors and
// `b` (n x nrhs) by the solution. Read column-major, `a` is A^T and `b` is B^T, so the system is X^T A^T = B^T: a solve
// from the right against the factors of A^T, then the row interchanges of the factorisation applied to the columns.
// Returns LAPACK's info (> 0: the matrix is singular).
inline int solve_row_major_(int n, int nrhs, double* a, double* b) {
  std::vector<int> ipiv(static_cast<std::size_t>(n));
  const int info = lu_factor_(n, a, n, ipiv.data());
  if (info != 0) return info;
  const double one = 1.0;
  dtrsm_("R", "U", "N", "N", &nrhs, &n, &one, a, &n, b, &nrhs);
  dtrsm_("R", "L", "N", "U", &nrhs, &n, &one, a, &n, b, &nrhs);
  for (int i = n - 1; i >= 0; --i) {
    const int j = ipiv[static_cast<std::size_t>(i)] - 1;
    if (j != i) {
      double* ci = b + static_cast<std::size_t>(i) * nrhs;
      std::swap_ranges(ci, ci + nrhs, b + static_cast<std::size_t>(j) * nrhs);
    }
  }
  return 0;
}

// Cholesky of an n x n block by halving: factor the first half, solve for the off-diagonal block, update the second
// half with one rank-k product, factor it.
inline int cholesky_rec_(bool upper, int n, double* a, int lda) {
  const char uplo = upper ? 'U' : 'L';
  if (n <= kCholLeaf) {
    int info = 0;
    dpotrf2_(&uplo, &n, a, &lda, &info);
    return info;
  }
  const int n1 = (n / 2 + 7) / 8 * 8, n2 = n - n1;
  const double one = 1.0, mone = -1.0;
  if (const int info = cholesky_rec_(upper, n1, a, lda)) return info;
  int info2 = 0;
  if (upper) {
    double* a12 = a + static_cast<std::size_t>(n1) * lda;
    double* a22 = a12 + n1;
    dtrsm_("L", "U", "T", "N", &n1, &n2, &one, a, &lda, a12, &lda);
    dsyrk_("U", "T", &n2, &n1, &mone, a12, &lda, &one, a22, &lda);
    info2 = cholesky_rec_(upper, n2, a22, lda);
  } else {
    double* a21 = a + n1;
    double* a22 = a21 + static_cast<std::size_t>(n1) * lda;
    dtrsm_("R", "L", "T", "N", &n2, &n1, &one, a, &lda, a21, &lda);
    dsyrk_("L", "N", &n2, &n1, &mone, a21, &lda, &one, a22, &lda);
    info2 = cholesky_rec_(upper, n2, a22, lda);
  }
  return info2 != 0 ? info2 + n1 : 0;
}
#endif

// Cholesky of the lower (upper = false) or upper triangle. info > 0 means the leading minor of that order is not
// positive definite.
inline int cholesky_factor_(bool upper, int n, double* a, int lda) {
#if PLUSS_LINALG_BLOCKED
  if (n >= kSmall) return cholesky_rec_(upper, n, a, lda);
#endif
  const char uplo = upper ? 'U' : 'L';
  int info = 0;
  dpotrf_(&uplo, &n, a, &lda, &info);
  return info;
}

#if PLUSS_LINALG_BLOCKED
// C := (I - V T^T V^T) C, the Householder reflectors of a panel applied to the columns to its right. V is m x k with a
// unit lower triangle on top (the panel as geqrt3 left it), T the upper triangular k x k factor, C is m x n, and work
// holds k x n values. This is LAPACK's larfb for this case, written on the triangular and matrix products directly:
// the routine in the library copies the block row by row and takes about ten times as long on large matrices.
inline void reflect_columns_(int m, int n, int k, const double* v, int ldv, const double* t, double* c, int ldc,
                             double* work) {
  const double one = 1.0, mone = -1.0;
  const int rest = m - k;
  for (int j = 0; j < n; ++j) std::copy_n(c + static_cast<std::size_t>(j) * ldc, k, work + static_cast<std::size_t>(j) * k);
  dtrmm_("L", "L", "T", "U", &k, &n, &one, v, &ldv, work, &k);
  if (rest > 0) dgemm_("T", "N", &k, &n, &rest, &one, v + k, &ldv, c + k, &ldc, &one, work, &k);
  dtrmm_("L", "U", "T", "N", &k, &n, &one, t, &k, work, &k);
  if (rest > 0) dgemm_("N", "N", &rest, &n, &k, &mone, v + k, &ldv, work, &k, &one, c + k, &ldc);
  dtrmm_("L", "L", "N", "U", &k, &n, &one, v, &ldv, work, &k);
  for (int j = 0; j < n; ++j) {
    double* column = c + static_cast<std::size_t>(j) * ldc;
    const double* w = work + static_cast<std::size_t>(j) * k;
    for (int i = 0; i < k; ++i) column[i] -= w[i];
  }
}
#endif

// QR of an m x n matrix: R on and above the diagonal, the Householder vectors below it and their scales in tau
// (length min(m, n)), the layout of LAPACK's geqrf.
inline int qr_factor_(int m, int n, double* a, int lda, double* tau) {
  int info = 0;
#if PLUSS_LINALG_BLOCKED
  const int k = std::min(m, n);
  if (k >= kSmall) {
    const int panel = std::min(kQrPanel, k);
    std::vector<double> t(static_cast<std::size_t>(panel) * panel);
    std::vector<double> w(static_cast<std::size_t>(std::max(n - panel, 1)) * panel);  // panel rows x trailing columns
    for (int j = 0; j < k; j += panel) {
      const int jb = std::min(panel, k - j), rows = m - j;
      double* head = a + j + static_cast<std::size_t>(j) * lda;
      dgeqrt3_(&rows, &jb, head, &lda, t.data(), &jb, &info);
      if (info != 0) return info;
      for (int i = 0; i < jb; ++i) tau[j + i] = t[static_cast<std::size_t>(i) * jb + i];
      const int cols = n - j - jb;
      if (cols > 0) {
        reflect_columns_(rows, cols, jb, head, lda, t.data(), a + j + static_cast<std::size_t>(j + jb) * lda, lda, w.data());
      }
    }
    return 0;
  }
#endif
  int lwork = -1;
  double wkopt = 0.0;
  dgeqrf_(&m, &n, a, &lda, tau, &wkopt, &lwork, &info);
  if (info != 0) return info;
  lwork = std::max(1, static_cast<int>(wkopt));
  std::vector<double> work(static_cast<std::size_t>(lwork), 0.0);
  dgeqrf_(&m, &n, a, &lda, tau, work.data(), &lwork, &info);
  return info;
}

}  // namespace pluss::subsp::math::linalg::detail
#endif
