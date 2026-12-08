// The portable decompositions Linux and Windows use: against what defines them (the product gives the matrix back, the
// factors are orthonormal) and against the system's decompositions where there are any.

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <pluss/subsp/math/linalg.h>

#include <cmath>
#include <complex>
#include <cstdint>
#include <random>
#include <vector>

namespace {

namespace portable = pluss::subsp::math::linalg::portable;
using portable::Matrix;
using Complex = std::complex<double>;

template <class T>
T draw(std::mt19937& rng);
template <>
double draw<double>(std::mt19937& rng) {
  return std::uniform_real_distribution<double>(-1.0, 1.0)(rng);
}
template <>
Complex draw<Complex>(std::mt19937& rng) {
  return {draw<double>(rng), draw<double>(rng)};
}

// Random, of the given rank (a product of thin factors), so that zero singular values and eigenvalues occur.
template <class T>
Matrix<T> random_matrix(std::size_t m, std::size_t n, std::size_t rank, std::mt19937& rng) {
  Matrix<T> left(m, rank);
  Matrix<T> right(rank, n);
  for (T& v : left.values) v = draw<T>(rng);
  for (T& v : right.values) v = draw<T>(rng);
  Matrix<T> out(m, n);
  for (std::size_t r = 0; r < m; ++r) {
    for (std::size_t c = 0; c < n; ++c) {
      for (std::size_t k = 0; k < rank; ++k) out(r, c) += left(r, k) * right(k, c);
    }
  }
  return out;
}

template <class T>
Matrix<T> times(const Matrix<T>& a, const Matrix<T>& b) {
  Matrix<T> out(a.rows, b.cols);
  for (std::size_t r = 0; r < a.rows; ++r) {
    for (std::size_t c = 0; c < b.cols; ++c) {
      for (std::size_t k = 0; k < a.cols; ++k) out(r, c) += a(r, k) * b(k, c);
    }
  }
  return out;
}

template <class T>
double largest_gap(const Matrix<T>& a, const Matrix<T>& b) {
  REQUIRE(a.rows == b.rows);
  REQUIRE(a.cols == b.cols);
  double gap = 0.0;
  for (std::size_t i = 0; i < a.values.size(); ++i) gap = std::max(gap, std::abs(a.values[i] - b.values[i]));
  return gap;
}

template <class T>
double off_orthonormal(const Matrix<T>& columns) {
  return largest_gap(times(columns.adjoint(), columns), Matrix<T>::identity(columns.cols, columns.cols));
}

constexpr double kTight = 1e-11;

template <class T>
void check_all() {
  std::mt19937 rng(11);
  const std::size_t shapes[][3] = {{1, 1, 1}, {5, 5, 5}, {8, 3, 3}, {3, 8, 3}, {7, 7, 2},
                                   {9, 4, 1}, {4, 9, 2}, {40, 40, 40}, {30, 12, 12}, {6, 6, 0}};
  for (const auto& [m, n, rank] : shapes) {
    INFO(m << " by " << n << " of rank " << rank);
    const Matrix<T> a = random_matrix<T>(m, n, rank, rng);

    for (const bool full : {false, true}) {
      const auto [q, r] = portable::qr(a, full);
      CHECK(q.cols == (full ? m : std::min(m, n)));
      CHECK(largest_gap(times(q, r), a) < kTight);
      CHECK(off_orthonormal(q) < kTight);
      for (std::size_t i = 0; i < r.rows; ++i) {
        for (std::size_t j = 0; j < std::min<std::size_t>(i, r.cols); ++j) CHECK(r(i, j) == T{});
      }

      const auto found = portable::svd(a, full);
      CHECK(found.u.cols == (full ? m : std::min(m, n)));
      CHECK(found.vh.rows == (full ? n : std::min(m, n)));
      CHECK(off_orthonormal(found.u) < kTight);
      CHECK(off_orthonormal(found.vh.adjoint()) < kTight);
      Matrix<T> scaled(found.u.cols, found.vh.rows);
      for (std::size_t i = 0; i < found.s.size(); ++i) scaled(i, i) = T{found.s[i]};
      CHECK(largest_gap(times(times(found.u, scaled), found.vh), a) < kTight);
      CHECK(std::is_sorted(found.s.rbegin(), found.s.rend()));
    }

    if (m == n) {
      Matrix<T> hermitian = a;
      for (std::size_t r = 0; r < m; ++r) {
        for (std::size_t c = 0; c < m; ++c) hermitian(r, c) = a(r, c) + portable::conj_of(a(c, r));
      }
      const auto found = portable::eigh(hermitian);
      CHECK(std::is_sorted(found.values.begin(), found.values.end()));
      CHECK(off_orthonormal(found.vectors) < kTight);
      Matrix<T> scaled = found.vectors;
      for (std::size_t r = 0; r < m; ++r) {
        for (std::size_t c = 0; c < m; ++c) scaled(r, c) *= T{found.values[c]};
      }
      CHECK(largest_gap(times(hermitian, found.vectors), scaled) < kTight);
    }
  }
}

}  // namespace

TEST_CASE("portable QR, SVD and eigen decompositions, real", "[linalg][portable]") { check_all<double>(); }
TEST_CASE("portable QR, SVD and eigen decompositions, complex", "[linalg][portable]") { check_all<Complex>(); }

// The glue returns the same shapes, types and values as the system path. Only where the decomposition is unique (QR
// with LAPACK's signs, singular values, eigenvalues) are values compared.
TEST_CASE("portable decompositions agree with the system's", "[linalg][portable]") {
  namespace linalg = pluss::subsp::math::linalg;
  const auto close = [](const pluss::Series& a, const pluss::Series& b, double tolerance) {
    REQUIRE(a.scalar_type() == b.scalar_type());
    REQUIRE(a.sizes() == b.sizes());
    CHECK((a - b).abs().max().to(pluss::ScalarType::Float64).item<double>() < tolerance);
  };
  for (const auto dtype : {pluss::ScalarType::Float64, pluss::ScalarType::Float32, pluss::ScalarType::Complex128,
                           pluss::ScalarType::Complex64}) {
    const double tolerance =
        dtype == pluss::ScalarType::Float32 || dtype == pluss::ScalarType::Complex64 ? 1e-4 : 1e-10;
    const pluss::Series wide = pluss::series::randn({6, 9}, pluss::ScalarType::Float32, 3).to(dtype);
    const pluss::Series square = pluss::series::randn({7, 7}, pluss::ScalarType::Float32, 4).to(dtype);
    for (const pluss::Series& a : {wide, square, wide.transpose(0, 1).contiguous()}) {
      for (const bool full : {false, true}) {
        const auto system_qr = linalg::qr(a, !full);
        const auto plain_qr = linalg::detail::qr_portable_(a, !full);
        // A complete Q has columns the matrix does not determine; the leading ones are unique.
        const std::int64_t unique = std::min(a.size(0), a.size(1));
        close(plain_qr.Q.slice(1, 0, unique), system_qr.Q.slice(1, 0, unique), tolerance);
        close(plain_qr.R, system_qr.R, tolerance);
        const auto system_svd = linalg::svd(a, full);
        const auto plain_svd = linalg::detail::svd_portable_(a, full);
        close(plain_svd.S, system_svd.S, tolerance);
        CHECK(plain_svd.U.sizes() == system_svd.U.sizes());
        CHECK(plain_svd.Vh.sizes() == system_svd.Vh.sizes());
        CHECK(plain_svd.U.scalar_type() == system_svd.U.scalar_type());
      }
    }
    const pluss::Series pages = pluss::series::randn({2, 5, 5}, pluss::ScalarType::Float32, 5).to(dtype);
    for (const bool upper : {false, true}) {
      const auto system = linalg::eigh(pages, upper);
      const auto plain = linalg::detail::eigh_portable_(pages, upper);
      close(plain.eigenvalues, system.eigenvalues, tolerance);
      CHECK(plain.eigenvectors.sizes() == system.eigenvectors.sizes());
      CHECK(plain.eigenvectors.scalar_type() == system.eigenvectors.scalar_type());
    }
  }
}
