#pragma once

// QR, singular value and symmetric/Hermitian eigen decompositions in plain C++, for the systems whose pluss build has
// no LAPACK (Linux and Windows; macOS uses Accelerate). Matrices are row-major, real or complex.
//   QR     Householder reflections with LAPACK's sign convention, so Q and R equal geqrf's.
//   SVD    one-sided Jacobi.
//   eigen  cyclic Jacobi.
// The Jacobi methods are accurate to the last digits, and slower than LAPACK on large matrices.

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numeric>
#include <vector>

#include "pluss/exception.h"

namespace pluss::subsp::math::linalg::portable {

inline double conj_of(double x) { return x; }
inline std::complex<double> conj_of(const std::complex<double>& x) { return std::conj(x); }
inline double real_of(double x) { return x; }
inline double real_of(const std::complex<double>& x) { return x.real(); }

inline constexpr int kMostSweeps = 80;  // Jacobi converges quadratically; real matrices need about ten

template <class T>
struct Matrix {
  std::size_t rows = 0;
  std::size_t cols = 0;
  std::vector<T> values;

  Matrix() = default;
  Matrix(std::size_t r, std::size_t c) : rows(r), cols(c), values(r * c, T{}) {}
  T& operator()(std::size_t r, std::size_t c) { return values[r * cols + c]; }
  const T& operator()(std::size_t r, std::size_t c) const { return values[r * cols + c]; }

  static Matrix identity(std::size_t r, std::size_t c) {
    Matrix out(r, c);
    for (std::size_t i = 0; i < std::min(r, c); ++i) out(i, i) = T{1};
    return out;
  }
  Matrix adjoint() const {
    Matrix out(cols, rows);
    for (std::size_t r = 0; r < rows; ++r) {
      for (std::size_t c = 0; c < cols; ++c) out(c, r) = conj_of((*this)(r, c));
    }
    return out;
  }
};

template <class T>
struct QrFactors {
  Matrix<T> q;
  Matrix<T> r;
};

// `full` keeps Q square and R as tall as the input; otherwise both are cut to the smaller extent.
template <class T>
QrFactors<T> qr(const Matrix<T>& a, bool full) {
  const std::size_t m = a.rows;
  const std::size_t n = a.cols;
  const std::size_t k = std::min(m, n);
  Matrix<T> work = a;
  Matrix<T> reflectors(m, k);  // column j holds the vector of reflection j, from row j down
  std::vector<T> scale(k, T{});

  for (std::size_t j = 0; j < k; ++j) {
    const T head = work(j, j);
    double below = 0.0;
    for (std::size_t i = j + 1; i < m; ++i) below = std::hypot(below, std::abs(work(i, j)));
    if (below == 0.0 && head == T{real_of(head)}) continue;  // already in the right form
    const double beta = -std::copysign(std::hypot(std::abs(head), below), real_of(head));
    scale[j] = (T{beta} - head) / T{beta};
    reflectors(j, j) = T{1};
    for (std::size_t i = j + 1; i < m; ++i) {
      reflectors(i, j) = work(i, j) / (head - T{beta});
      work(i, j) = T{};
    }
    work(j, j) = T{beta};
    for (std::size_t c = j + 1; c < n; ++c) {
      T along{};
      for (std::size_t i = j; i < m; ++i) along += conj_of(reflectors(i, j)) * work(i, c);
      along *= conj_of(scale[j]);
      for (std::size_t i = j; i < m; ++i) work(i, c) -= reflectors(i, j) * along;
    }
  }

  QrFactors<T> out{Matrix<T>::identity(m, full ? m : k), Matrix<T>(full ? m : k, n)};
  for (std::size_t j = k; j-- > 0;) {
    for (std::size_t c = 0; c < out.q.cols; ++c) {
      T along{};
      for (std::size_t i = j; i < m; ++i) along += conj_of(reflectors(i, j)) * out.q(i, c);
      along *= scale[j];
      for (std::size_t i = j; i < m; ++i) out.q(i, c) -= reflectors(i, j) * along;
    }
  }
  for (std::size_t r = 0; r < out.r.rows; ++r) {
    for (std::size_t c = r; c < n; ++c) out.r(r, c) = work(r, c);
  }
  return out;
}

// The unitary 2 by 2 turn that zeroes `off` in the Hermitian pair [[first, off], [conj(off), second]]. Both Jacobi
// methods are built on it.
template <class T>
struct Turn {
  T pp, pq, qp, qq;

  Turn(double first, double second, T off) {
    const double size = std::abs(off);
    const T phase = off / T{size};
    const double theta = (second - first) / (2.0 * size);
    const double t = std::copysign(1.0, theta) / (std::abs(theta) + std::hypot(1.0, theta));
    const double c = 1.0 / std::hypot(1.0, t);
    const double s = t * c;
    pp = T{c};
    pq = T{s};
    qp = T{-s} * conj_of(phase);
    qq = T{c} * conj_of(phase);
  }

  // m := m * turn, on columns p and q
  void columns(Matrix<T>& m, std::size_t p, std::size_t q) const {
    for (std::size_t i = 0; i < m.rows; ++i) {
      const T x = m(i, p);
      const T y = m(i, q);
      m(i, p) = x * pp + y * qp;
      m(i, q) = x * pq + y * qq;
    }
  }
  // m := adjoint(turn) * m, on rows p and q
  void rows(Matrix<T>& m, std::size_t p, std::size_t q) const {
    for (std::size_t i = 0; i < m.cols; ++i) {
      const T x = m(p, i);
      const T y = m(q, i);
      m(p, i) = conj_of(pp) * x + conj_of(qp) * y;
      m(q, i) = conj_of(pq) * x + conj_of(qq) * y;
    }
  }
};

template <class T>
double frobenius(const Matrix<T>& a) {
  double total = 0.0;
  for (const T& v : a.values) total = std::hypot(total, std::abs(v));
  return total;
}

// The order that sorts `keys`, largest first or smallest first.
inline std::vector<std::size_t> order_of(const std::vector<double>& keys, bool descending) {
  std::vector<std::size_t> order(keys.size());
  std::iota(order.begin(), order.end(), std::size_t{0});
  std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    return descending ? keys[a] > keys[b] : keys[a] < keys[b];
  });
  return order;
}

template <class T>
struct Eigen {
  std::vector<double> values;  // ascending
  Matrix<T> vectors;           // in columns
};

// `a` must be Hermitian (both triangles filled).
template <class T>
Eigen<T> eigh(Matrix<T> a) {
  const std::size_t n = a.rows;
  Matrix<T> vectors = Matrix<T>::identity(n, n);
  const double negligible = std::numeric_limits<double>::epsilon() * frobenius(a);
  bool turned = true;
  for (int sweep = 0; turned; ++sweep) {
    PLUSS_CHECK(sweep < kMostSweeps, "subsp::math::linalg::eigh: the eigenvalues did not converge");
    turned = false;
    for (std::size_t p = 0; p + 1 < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        if (!(std::abs(a(p, q)) > negligible)) continue;
        const Turn<T> turn(real_of(a(p, p)), real_of(a(q, q)), a(p, q));
        turn.columns(a, p, q);
        turn.rows(a, p, q);
        a(p, q) = a(q, p) = T{};
        a(p, p) = T{real_of(a(p, p))};
        a(q, q) = T{real_of(a(q, q))};
        turn.columns(vectors, p, q);
        turned = true;
      }
    }
  }
  std::vector<double> diagonal(n);
  for (std::size_t i = 0; i < n; ++i) diagonal[i] = real_of(a(i, i));
  const auto order = order_of(diagonal, false);
  Eigen<T> out{std::vector<double>(n), Matrix<T>(n, n)};
  for (std::size_t j = 0; j < n; ++j) {
    out.values[j] = diagonal[order[j]];
    for (std::size_t i = 0; i < n; ++i) out.vectors(i, j) = vectors(i, order[j]);
  }
  return out;
}

template <class T>
struct Svd {
  Matrix<T> u;
  std::vector<double> s;  // descending
  Matrix<T> vh;
};

// a = u * diag(s) * vh. `full` makes u and vh square.
template <class T>
Svd<T> svd(const Matrix<T>& a, bool full) {
  if (a.rows < a.cols) {  // work on the tall form and swap the sides back
    Svd<T> other = svd(a.adjoint(), full);
    return {other.vh.adjoint(), std::move(other.s), other.u.adjoint()};
  }
  const std::size_t m = a.rows;
  const std::size_t n = a.cols;
  Matrix<T> u = a;
  Matrix<T> v = Matrix<T>::identity(n, n);
  const double eps = std::numeric_limits<double>::epsilon();
  const double negligible = eps * frobenius(a);  // a column this short is zero
  const auto length = [&](std::size_t j) {
    double total = 0.0;
    for (std::size_t i = 0; i < m; ++i) total = std::hypot(total, std::abs(u(i, j)));
    return total;
  };
  bool turned = true;
  for (int sweep = 0; turned; ++sweep) {
    PLUSS_CHECK(sweep < kMostSweeps, "subsp::math::linalg::svd: the singular values did not converge");
    turned = false;
    for (std::size_t p = 0; p + 1 < n; ++p) {
      for (std::size_t q = p + 1; q < n; ++q) {
        const double first = length(p);
        const double second = length(q);
        if (!(first > negligible && second > negligible)) continue;
        T overlap{};
        for (std::size_t i = 0; i < m; ++i) overlap += conj_of(u(i, p)) * u(i, q);
        if (!(std::abs(overlap) > eps * first * second)) continue;  // already at right angles
        const Turn<T> turn(first * first, second * second, overlap);
        turn.columns(u, p, q);
        turn.columns(v, p, q);
        turned = true;
      }
    }
  }

  std::vector<double> lengths(n);
  for (std::size_t j = 0; j < n; ++j) lengths[j] = length(j);
  const auto order = order_of(lengths, true);
  std::size_t rank = 0;
  while (rank < n && lengths[order[rank]] > negligible) ++rank;

  Svd<T> out{Matrix<T>(m, full ? m : n), std::vector<double>(n), Matrix<T>(n, n)};
  Matrix<T> known(m, rank);
  for (std::size_t j = 0; j < n; ++j) {
    const std::size_t from = order[j];
    out.s[j] = lengths[from];
    for (std::size_t i = 0; i < n; ++i) out.vh(j, i) = conj_of(v(i, from));
    if (j >= rank) continue;
    for (std::size_t i = 0; i < m; ++i) out.u(i, j) = known(i, j) = u(i, from) / T{lengths[from]};
  }
  // Columns the matrix says nothing about (zero singular values, and those past n) complete an orthonormal set.
  if (rank < out.u.cols) {
    const Matrix<T> basis = rank == 0 ? Matrix<T>::identity(m, m) : qr(known, true).q;
    for (std::size_t j = rank; j < out.u.cols; ++j) {
      for (std::size_t i = 0; i < m; ++i) out.u(i, j) = basis(i, j);
    }
  }
  return out;
}

}  // namespace pluss::subsp::math::linalg::portable
