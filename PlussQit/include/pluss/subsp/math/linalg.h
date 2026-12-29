#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "pluss/codem/series_factory.h"
#include "pluss/subsp/math/linalg_portable.h"

#include "pluss/subsp/math/linalg_lapack.h"
#include "pluss/subsp/math/linalg_blocked.h"

namespace pluss::subsp::math::linalg {

struct QRResult {
  Series Q = pluss::series::undefined();
  Series R = pluss::series::undefined();
};

struct SVDResult {
  Series U = pluss::series::undefined();
  Series S = pluss::series::undefined();
  Series Vh = pluss::series::undefined();
};

struct EighResult {
  Series eigenvalues = pluss::series::undefined();   // ascending, shape (n,)
  Series eigenvectors = pluss::series::undefined();  // columns are eigenvectors, shape (n,n)
};

inline SVDResult svd(const Series& a, bool full_matrices);

namespace detail {

inline Config cpu_f64_cfg_() {
  return Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
}

inline void require_2d_(const Series& a, const char* op) {
  if (!a.defined() || a.dim() != 2) {
    ::pluss::throw_error(std::string(op) + ": expected a defined 2D Series");
  }
}

inline void require_square_(const Series& a, const char* op) {
  require_2d_(a, op);
  if (a.sizes()[0] != a.sizes()[1]) {
    ::pluss::throw_error(std::string(op) + ": expected square matrix");
  }
}

// Row-major flat copy of any-rank real data: host<T>() keeps the rank, a flat vector needs items<T>() on a rank-one view.
inline std::vector<double> flat_f64_(const Series& a) {
  return a.contiguous().reshape({a.numel()}).items<double>();
}

inline std::vector<double> to_row_major_f64_(const Series& a) {
  auto cpu = a.to(pluss::pCPU, ScalarType::Float64).contiguous();
  return cpu.reshape({cpu.numel()}).items<double>();
}

// The values of a real matrix as contiguous float64 on the CPU, without a copy when it already is.
inline Series cpu_f64_contiguous_(const Series& a) {
  return a.to(pluss::pCPU, ScalarType::Float64).contiguous();
}

inline const double* f64_data_(const Series& cpu) { return reinterpret_cast<const double*>(cpu.raw_data()); }

inline bool is_complex_(const Series& a) {
  return a.scalar_type() == ScalarType::Complex64 ||
      a.scalar_type() == ScalarType::Complex128;
}

inline std::vector<std::complex<double>> to_row_major_c128_(const Series& a) {
  auto cpu = a.to(pluss::pCPU, ScalarType::Complex128).contiguous();
  return cpu.host<std::complex<double>>().array().data;
}

inline Series complex_matrix_from_row_major_(
    const std::vector<std::complex<double>>& row,
    std::int64_t m,
    std::int64_t n,
    ScalarType dtype) {
  auto out = pluss::make_series(
      row,
      {m, n},
      Config{}.with_dtype(ScalarType::Complex128).with_platform(pluss::pCPU));
  return dtype == ScalarType::Complex64 ? out.to(ScalarType::Complex64) : out;
}

inline Series matrix_from_row_major_(const std::vector<double>& row, std::int64_t m, std::int64_t n) {
  return pluss::make_series(row, {m, n}, cpu_f64_cfg_());
}

inline Series vector_from_values_(const std::vector<double>& vals) {
  return pluss::make_series(vals, {static_cast<std::int64_t>(vals.size())}, cpu_f64_cfg_());
}

inline Series scalar_from_value_(double v) {
  return pluss::make_series(v, cpu_f64_cfg_());
}

inline Series complex_scalar_from_value_(std::complex<double> v, ScalarType dtype) {
  auto out = pluss::make_series(
      std::vector<std::complex<double>>{v},
      std::vector<std::int64_t>{},
      Config{}.with_dtype(ScalarType::Complex128).with_platform(pluss::pCPU));
  return dtype == ScalarType::Complex64 ? out.to(ScalarType::Complex64) : out;
}

inline Series complex_vector_from_values_(
    const std::vector<std::complex<double>>& values,
    ScalarType dtype) {
  auto out = pluss::make_series(
      values,
      {static_cast<std::int64_t>(values.size())},
      Config{}.with_dtype(ScalarType::Complex128).with_platform(pluss::pCPU));
  return dtype == ScalarType::Complex64 ? out.to(ScalarType::Complex64) : out;
}

// dst[c * rows + r] = src[r * cols + c], in square tiles so that both sides are read and written along
// cache lines (the plain double loop strides one of them by a whole row for every element).
template <typename T>
inline std::vector<T> transpose_tiled_(const T* src, std::int64_t rows, std::int64_t cols) {
  std::vector<T> dst(static_cast<std::size_t>(rows * cols));
  constexpr std::int64_t tile = 32;
  for (std::int64_t r0 = 0; r0 < rows; r0 += tile) {
    const std::int64_t r1 = std::min(rows, r0 + tile);
    for (std::int64_t c0 = 0; c0 < cols; c0 += tile) {
      const std::int64_t c1 = std::min(cols, c0 + tile);
      for (std::int64_t r = r0; r < r1; ++r) {
        for (std::int64_t c = c0; c < c1; ++c) {
          dst[static_cast<std::size_t>(c * rows + r)] = src[static_cast<std::size_t>(r * cols + c)];
        }
      }
    }
  }
  return dst;
}

template <typename T>
inline std::vector<T> transpose_tiled_(const std::vector<T>& src, std::int64_t rows, std::int64_t cols) {
  return transpose_tiled_(src.data(), rows, cols);
}

inline std::vector<double> row_to_col_major_(const std::vector<double>& row, std::int64_t m, std::int64_t n) {
  return transpose_tiled_(row, m, n);
}

inline std::vector<double> col_to_row_major_(const std::vector<double>& col, std::int64_t m, std::int64_t n) {
  return transpose_tiled_(col, n, m);
}

template <typename T>
inline std::vector<T> row_to_col_major_t_(const std::vector<T>& row, std::int64_t m, std::int64_t n) {
  return transpose_tiled_(row, m, n);
}

template <typename T>
inline std::vector<T> col_to_row_major_t_(const std::vector<T>& col, std::int64_t m, std::int64_t n) {
  return transpose_tiled_(col, n, m);
}

inline std::vector<double> identity_(std::int64_t n) {
  std::vector<double> out(static_cast<std::size_t>(n * n), 0.0);
  for (std::int64_t i = 0; i < n; ++i) out[static_cast<std::size_t>(i * n + i)] = 1.0;
  return out;
}

template <typename T>
inline std::vector<T> identity_t_(std::int64_t n) {
  std::vector<T> out(static_cast<std::size_t>(n * n), T{});
  for (std::int64_t i = 0; i < n; ++i) {
    out[static_cast<std::size_t>(i * n + i)] = T{1};
  }
  return out;
}

inline std::vector<double> transpose_(const std::vector<double>& a, std::int64_t m, std::int64_t n) {
  std::vector<double> out(static_cast<std::size_t>(m * n), 0.0);
  for (std::int64_t r = 0; r < m; ++r) {
    for (std::int64_t c = 0; c < n; ++c) {
      out[static_cast<std::size_t>(c * m + r)] = a[static_cast<std::size_t>(r * n + c)];
    }
  }
  return out;
}

inline std::vector<double> matmul_(const std::vector<double>& a, std::int64_t m, std::int64_t k,
                                   const std::vector<double>& b, std::int64_t n) {
  std::vector<double> out(static_cast<std::size_t>(m * n), 0.0);
  for (std::int64_t i = 0; i < m; ++i) {
    for (std::int64_t p = 0; p < k; ++p) {
      const double av = a[static_cast<std::size_t>(i * k + p)];
      const std::size_t bbase = static_cast<std::size_t>(p * n);
      const std::size_t obase = static_cast<std::size_t>(i * n);
      for (std::int64_t j = 0; j < n; ++j) {
        out[obase + static_cast<std::size_t>(j)] += av * b[bbase + static_cast<std::size_t>(j)];
      }
    }
  }
  return out;
}

template <typename T>
inline std::vector<T> matmul_t_(
    const std::vector<T>& a,
    std::int64_t m,
    std::int64_t k,
    const std::vector<T>& b,
    std::int64_t n) {
  std::vector<T> out(static_cast<std::size_t>(m * n), T{});
  if constexpr (std::is_same_v<T, std::complex<double>>) {
    // The product of two std::complex numbers checks for NaN and infinity on every multiply; the four-product form below does not, and the
    // inner loop vectorizes. The sums are those of the plain definition, so finite inputs give the same numbers.
    const double* ap = reinterpret_cast<const double*>(a.data());
    const double* bp = reinterpret_cast<const double*>(b.data());
    double* op = reinterpret_cast<double*>(out.data());
    for (std::int64_t i = 0; i < m; ++i) {
      double* orow = op + 2 * i * n;
      for (std::int64_t p = 0; p < k; ++p) {
        const double ar = ap[2 * (i * k + p)], ai = ap[2 * (i * k + p) + 1];
        const double* brow = bp + 2 * p * n;
        for (std::int64_t j = 0; j < n; ++j) {
          const double br = brow[2 * j], bi = brow[2 * j + 1];
          orow[2 * j] += ar * br - ai * bi;
          orow[2 * j + 1] += ar * bi + ai * br;
        }
      }
    }
    return out;
  }
  for (std::int64_t i = 0; i < m; ++i) {
    for (std::int64_t p = 0; p < k; ++p) {
      const T av = a[static_cast<std::size_t>(i * k + p)];
      for (std::int64_t j = 0; j < n; ++j) {
        out[static_cast<std::size_t>(i * n + j)] +=
            av * b[static_cast<std::size_t>(p * n + j)];
      }
    }
  }
  return out;
}

template <typename T>
inline T det_gauss_t_(const std::vector<T>& in, std::int64_t n) {
  std::vector<T> m = in;
  int sign = 1;
  for (std::int64_t k = 0; k < n; ++k) {
    std::int64_t pivot = k;
    double largest = std::abs(m[static_cast<std::size_t>(k * n + k)]);
    for (std::int64_t r = k + 1; r < n; ++r) {
      const double candidate = std::abs(m[static_cast<std::size_t>(r * n + k)]);
      if (candidate > largest) {
        largest = candidate;
        pivot = r;
      }
    }
    if (largest == 0.0) return T{};
    if (pivot != k) {
      for (std::int64_t c = 0; c < n; ++c) {
        std::swap(m[static_cast<std::size_t>(k * n + c)],
                  m[static_cast<std::size_t>(pivot * n + c)]);
      }
      sign = -sign;
    }
    for (std::int64_t r = k + 1; r < n; ++r) {
      const T factor = m[static_cast<std::size_t>(r * n + k)] /
          m[static_cast<std::size_t>(k * n + k)];
      for (std::int64_t c = k + 1; c < n; ++c) {
        m[static_cast<std::size_t>(r * n + c)] -=
            factor * m[static_cast<std::size_t>(k * n + c)];
      }
    }
  }
  T result{static_cast<double>(sign)};
  for (std::int64_t i = 0; i < n; ++i) {
    result *= m[static_cast<std::size_t>(i * n + i)];
  }
  return result;
}

template <typename T>
inline std::vector<T> inverse_gauss_t_(const std::vector<T>& in, std::int64_t n) {
  std::vector<T> aug(static_cast<std::size_t>(n * 2 * n), T{});
  for (std::int64_t r = 0; r < n; ++r) {
    for (std::int64_t c = 0; c < n; ++c) {
      aug[static_cast<std::size_t>(r * (2 * n) + c)] =
          in[static_cast<std::size_t>(r * n + c)];
    }
    aug[static_cast<std::size_t>(r * (2 * n) + n + r)] = T{1};
  }
  for (std::int64_t k = 0; k < n; ++k) {
    std::int64_t pivot = k;
    double largest = std::abs(aug[static_cast<std::size_t>(k * (2 * n) + k)]);
    for (std::int64_t r = k + 1; r < n; ++r) {
      const double candidate = std::abs(aug[static_cast<std::size_t>(r * (2 * n) + k)]);
      if (candidate > largest) {
        largest = candidate;
        pivot = r;
      }
    }
    if (largest == 0.0) {
      ::pluss::throw_error("subsp::math::linalg::inverse: singular matrix");
    }
    if (pivot != k) {
      for (std::int64_t c = 0; c < 2 * n; ++c) {
        std::swap(aug[static_cast<std::size_t>(k * (2 * n) + c)],
                  aug[static_cast<std::size_t>(pivot * (2 * n) + c)]);
      }
    }
    const T diagonal = aug[static_cast<std::size_t>(k * (2 * n) + k)];
    for (std::int64_t c = 0; c < 2 * n; ++c) {
      aug[static_cast<std::size_t>(k * (2 * n) + c)] /= diagonal;
    }
    for (std::int64_t r = 0; r < n; ++r) {
      if (r == k) continue;
      const T factor = aug[static_cast<std::size_t>(r * (2 * n) + k)];
      for (std::int64_t c = 0; c < 2 * n; ++c) {
        aug[static_cast<std::size_t>(r * (2 * n) + c)] -=
            factor * aug[static_cast<std::size_t>(k * (2 * n) + c)];
      }
    }
  }
  std::vector<T> out(static_cast<std::size_t>(n * n));
  for (std::int64_t r = 0; r < n; ++r) {
    for (std::int64_t c = 0; c < n; ++c) {
      out[static_cast<std::size_t>(r * n + c)] =
          aug[static_cast<std::size_t>(r * (2 * n) + n + c)];
    }
  }
  return out;
}

inline std::vector<double> det_lu_and_sign_(const std::vector<double>& in, std::int64_t n, int* sign_out) {
  std::vector<double> m = in;
  int sign = 1;
  for (std::int64_t k = 0; k < n; ++k) {
    std::int64_t piv = k;
    double maxv = std::abs(m[static_cast<std::size_t>(k * n + k)]);
    for (std::int64_t r = k + 1; r < n; ++r) {
      const double v = std::abs(m[static_cast<std::size_t>(r * n + k)]);
      if (v > maxv) {
        maxv = v;
        piv = r;
      }
    }
    if (maxv < 1e-18) {
      if (sign_out) *sign_out = 0;
      return m;
    }
    if (piv != k) {
      for (std::int64_t c = k; c < n; ++c) {
        std::swap(m[static_cast<std::size_t>(k * n + c)], m[static_cast<std::size_t>(piv * n + c)]);
      }
      sign = -sign;
    }
    const double akk = m[static_cast<std::size_t>(k * n + k)];
    for (std::int64_t r = k + 1; r < n; ++r) {
      const double f = m[static_cast<std::size_t>(r * n + k)] / akk;
      m[static_cast<std::size_t>(r * n + k)] = 0.0;
      for (std::int64_t c = k + 1; c < n; ++c) {
        m[static_cast<std::size_t>(r * n + c)] -= f * m[static_cast<std::size_t>(k * n + c)];
      }
    }
  }
  if (sign_out) *sign_out = sign;
  return m;
}

inline double det_gauss_(const std::vector<double>& in, std::int64_t n) {
  int sign = 1;
  auto m = det_lu_and_sign_(in, n, &sign);
  if (sign == 0) return 0.0;
  double d = static_cast<double>(sign);
  for (std::int64_t i = 0; i < n; ++i) {
    d *= m[static_cast<std::size_t>(i * n + i)];
  }
  return d;
}

inline std::vector<double> inverse_gauss_(const std::vector<double>& in, std::int64_t n) {
  std::vector<double> aug(static_cast<std::size_t>(n * 2 * n), 0.0);
  for (std::int64_t r = 0; r < n; ++r) {
    for (std::int64_t c = 0; c < n; ++c) aug[static_cast<std::size_t>(r * (2 * n) + c)] = in[static_cast<std::size_t>(r * n + c)];
    aug[static_cast<std::size_t>(r * (2 * n) + (n + r))] = 1.0;
  }
  for (std::int64_t k = 0; k < n; ++k) {
    std::int64_t piv = k;
    double maxv = std::abs(aug[static_cast<std::size_t>(k * (2 * n) + k)]);
    for (std::int64_t r = k + 1; r < n; ++r) {
      const double v = std::abs(aug[static_cast<std::size_t>(r * (2 * n) + k)]);
      if (v > maxv) {
        maxv = v;
        piv = r;
      }
    }
    if (maxv <= 1e-18) {
      ::pluss::throw_error("subsp::math::linalg::inverse: singular matrix");
    }
    if (piv != k) {
      for (std::int64_t c = 0; c < 2 * n; ++c) {
        std::swap(aug[static_cast<std::size_t>(k * (2 * n) + c)], aug[static_cast<std::size_t>(piv * (2 * n) + c)]);
      }
    }
    const double diag = aug[static_cast<std::size_t>(k * (2 * n) + k)];
    for (std::int64_t c = 0; c < 2 * n; ++c) aug[static_cast<std::size_t>(k * (2 * n) + c)] /= diag;
    for (std::int64_t r = 0; r < n; ++r) {
      if (r == k) continue;
      const double f = aug[static_cast<std::size_t>(r * (2 * n) + k)];
      if (f == 0.0) continue;
      for (std::int64_t c = 0; c < 2 * n; ++c) aug[static_cast<std::size_t>(r * (2 * n) + c)] -= f * aug[static_cast<std::size_t>(k * (2 * n) + c)];
    }
  }
  std::vector<double> inv(static_cast<std::size_t>(n * n), 0.0);
  for (std::int64_t r = 0; r < n; ++r) {
    for (std::int64_t c = 0; c < n; ++c) inv[static_cast<std::size_t>(r * n + c)] = aug[static_cast<std::size_t>(r * (2 * n) + (n + c))];
  }
  return inv;
}

inline std::vector<double> cholesky_lower_(const std::vector<double>& in, std::int64_t n) {
  std::vector<double> out(static_cast<std::size_t>(n * n), 0.0);
  for (std::int64_t i = 0; i < n; ++i) {
    for (std::int64_t j = 0; j <= i; ++j) {
      double s = in[static_cast<std::size_t>(i * n + j)];
      for (std::int64_t k = 0; k < j; ++k) {
        s -= out[static_cast<std::size_t>(i * n + k)] * out[static_cast<std::size_t>(j * n + k)];
      }
      if (i == j) {
        if (s <= 0.0) ::pluss::throw_error("subsp::math::linalg::cholesky: matrix is not SPD");
        out[static_cast<std::size_t>(i * n + j)] = std::sqrt(s);
      } else {
        out[static_cast<std::size_t>(i * n + j)] = s / out[static_cast<std::size_t>(j * n + j)];
      }
    }
  }
  return out;
}

inline std::vector<double> triangular_solve_(const std::vector<double>& b, const std::vector<double>& a,
                                             std::int64_t n, std::int64_t nrhs, bool upper, bool unitriangular) {
  std::vector<double> x = b;
  if (!upper) {
    for (std::int64_t c = 0; c < nrhs; ++c) {
      for (std::int64_t i = 0; i < n; ++i) {
        double s = x[static_cast<std::size_t>(i * nrhs + c)];
        for (std::int64_t k = 0; k < i; ++k) s -= a[static_cast<std::size_t>(i * n + k)] * x[static_cast<std::size_t>(k * nrhs + c)];
        const double d = unitriangular ? 1.0 : a[static_cast<std::size_t>(i * n + i)];
        x[static_cast<std::size_t>(i * nrhs + c)] = s / d;
      }
    }
    return x;
  }
  for (std::int64_t c = 0; c < nrhs; ++c) {
    for (std::int64_t i = n - 1; i >= 0; --i) {
      double s = x[static_cast<std::size_t>(i * nrhs + c)];
      for (std::int64_t k = i + 1; k < n; ++k) s -= a[static_cast<std::size_t>(i * n + k)] * x[static_cast<std::size_t>(k * nrhs + c)];
      const double d = unitriangular ? 1.0 : a[static_cast<std::size_t>(i * n + i)];
      x[static_cast<std::size_t>(i * nrhs + c)] = s / d;
    }
  }
  return x;
}

inline std::vector<double> matrix_power_(const std::vector<double>& in, std::int64_t n, std::int64_t e) {
  if (e == 0) return identity_(n);
  std::vector<double> base = in;
  const std::uint64_t p_abs = e < 0
      ? static_cast<std::uint64_t>(-(e + 1)) + 1ULL
      : static_cast<std::uint64_t>(e);
  std::uint64_t p = p_abs;
  if (e < 0) base = inverse_gauss_(base, n);
  std::vector<double> out = identity_(n);
  while (p > 0) {
    if (p & 1ULL) out = matmul_(out, n, n, base, n);
    p >>= 1ULL;
    if (p) base = matmul_(base, n, n, base, n);
  }
  return out;
}

inline std::vector<double> matrix_exp_(const std::vector<double>& in, std::int64_t n) {
  double norm_inf = 0.0;
  for (std::int64_t r = 0; r < n; ++r) {
    double row_sum = 0.0;
    for (std::int64_t c = 0; c < n; ++c) {
      row_sum += std::abs(in[static_cast<std::size_t>(r * n + c)]);
    }
    norm_inf = std::max(norm_inf, row_sum);
  }
  const std::int64_t squarings = norm_inf > 1.0
      ? static_cast<std::int64_t>(std::ceil(std::log2(norm_inf)))
      : 0;
  const double scale = std::ldexp(1.0, -static_cast<int>(squarings));
  std::vector<double> scaled = in;
  for (double& value : scaled) value *= scale;

  std::vector<double> out = identity_(n);
  std::vector<double> term = identity_(n);
  for (std::int64_t k = 1; k <= 18; ++k) {
    term = matmul_(term, n, n, scaled, n);
    const double invk = 1.0 / static_cast<double>(k);
    for (double& v : term) v *= invk;
    for (std::size_t i = 0; i < out.size(); ++i) out[i] += term[i];
  }
  for (std::int64_t i = 0; i < squarings; ++i) {
    out = matmul_(out, n, n, out, n);
  }
  return out;
}

template <typename T>
inline std::vector<T> matrix_exp_t_(const std::vector<T>& in, std::int64_t n) {
  double norm_inf = 0.0;
  for (std::int64_t r = 0; r < n; ++r) {
    double row_sum = 0.0;
    for (std::int64_t c = 0; c < n; ++c) {
      row_sum += std::abs(in[static_cast<std::size_t>(r * n + c)]);
    }
    norm_inf = std::max(norm_inf, row_sum);
  }
  const std::int64_t squarings = norm_inf > 0.5
      ? static_cast<std::int64_t>(std::ceil(std::log2(norm_inf / 0.5)))
      : 0;
  const double scale = std::ldexp(1.0, -static_cast<int>(squarings));
  std::vector<T> scaled = in;
  for (T& value : scaled) value *= scale;

  std::vector<T> out = identity_t_<T>(n);
  std::vector<T> term = identity_t_<T>(n);
  for (std::int64_t k = 1; k <= 40; ++k) {
    term = matmul_t_(term, n, n, scaled, n);
    for (T& value : term) value /= static_cast<double>(k);
    for (std::size_t i = 0; i < out.size(); ++i) out[i] += term[i];
    // The series has converged when a term is below rounding next to the sum (with the norm scaled to 0.5 that is about 17 terms, not 40).
    double largest_term = 0.0, largest_sum = 0.0;
    for (std::size_t i = 0; i < out.size(); ++i) {
      largest_term = std::max(largest_term, std::abs(term[i]));
      largest_sum = std::max(largest_sum, std::abs(out[i]));
    }
    if (largest_term <= 1e-19 * largest_sum) break;
  }
  for (std::int64_t i = 0; i < squarings; ++i) {
    out = matmul_t_(out, n, n, out, n);
  }
  return out;
}

inline std::vector<double> matrix_exp_frechet_adjoint_(
    const std::vector<double>& a,
    const std::vector<double>& grad,
    std::int64_t n) {
  const std::int64_t block_n = 2 * n;
  std::vector<double> block(static_cast<std::size_t>(block_n * block_n), 0.0);
  for (std::int64_t r = 0; r < n; ++r) {
    for (std::int64_t c = 0; c < n; ++c) {
      const double at = a[static_cast<std::size_t>(c * n + r)];
      block[static_cast<std::size_t>(r * block_n + c)] = at;
      block[static_cast<std::size_t>((r + n) * block_n + (c + n))] = at;
      block[static_cast<std::size_t>(r * block_n + (c + n))] =
          grad[static_cast<std::size_t>(r * n + c)];
    }
  }
  const auto exponential = matrix_exp_(block, block_n);
  std::vector<double> out(static_cast<std::size_t>(n * n), 0.0);
  for (std::int64_t r = 0; r < n; ++r) {
    for (std::int64_t c = 0; c < n; ++c) {
      out[static_cast<std::size_t>(r * n + c)] =
          exponential[static_cast<std::size_t>(r * block_n + (c + n))];
    }
  }
  return out;
}

} // namespace detail

inline Series det(const Series& a) {
  detail::require_square_(a, "subsp::math::linalg::det");
  const auto n64 = a.sizes()[0];
#if PLUSS_LINALG_LAPACK
  const detail::BlasThreads blas_threads(detail::blas_threads_for_(detail::Solver::Lu, n64));
#endif
  if (detail::is_complex_(a)) {
#if PLUSS_LINALG_LAPACK
    int n = static_cast<int>(n64);
    auto col = detail::row_to_col_major_t_(detail::to_row_major_c128_(a), n, n);
    std::vector<int> ipiv(static_cast<std::size_t>(n));
    int info = 0;
    zgetrf_(&n, &n, col.data(), &n, ipiv.data(), &info);
    if (info < 0) ::pluss::throw_error("subsp::math::linalg::det: invalid LAPACK arg");
    std::complex<double> value =
        info > 0 ? std::complex<double>{} : std::complex<double>{1.0, 0.0};
    if (info == 0) {
      for (int i = 0; i < n; ++i) {
        value *= col[static_cast<std::size_t>(i * n + i)];
        if (ipiv[static_cast<std::size_t>(i)] != i + 1) value = -value;
      }
    }
#else
    const auto value = detail::det_gauss_t_(detail::to_row_major_c128_(a), n64);
#endif
    return detail::complex_scalar_from_value_(value, a.scalar_type());
  }
#if PLUSS_LINALG_LAPACK
  int n = static_cast<int>(n64);
  // A row-major matrix read as column-major is its transpose, which has the same determinant: no transposition.
  const auto src = detail::cpu_f64_contiguous_(a);
  const double* values = detail::f64_data_(src);
  std::vector<double> col(values, values + static_cast<std::size_t>(n) * n);
  std::vector<int> ipiv(static_cast<std::size_t>(n));
  const int info = detail::lu_factor_(n, col.data(), n, ipiv.data());
  if (info < 0) ::pluss::throw_error("subsp::math::linalg::det: invalid LAPACK arg");
  if (info > 0) return detail::scalar_from_value_(0.0);
  double d = 1.0;
  int sign = 1;
  for (int i = 0; i < n; ++i) {
    d *= col[static_cast<std::size_t>(i * n + i)];
    if (ipiv[static_cast<std::size_t>(i)] != (i + 1)) sign = -sign;
  }
  return detail::scalar_from_value_(sign * d);
#else
  const auto row = detail::to_row_major_f64_(a);
  return detail::scalar_from_value_(detail::det_gauss_(row, n64));
#endif
}

inline Series inverse(const Series& a) {
  detail::require_square_(a, "subsp::math::linalg::inverse");
  const auto n64 = a.sizes()[0];
#if PLUSS_LINALG_LAPACK
  const detail::BlasThreads blas_threads(detail::blas_threads_for_(detail::Solver::Inverse, n64));
#endif
  if (detail::is_complex_(a)) {
#if PLUSS_LINALG_LAPACK
    int n = static_cast<int>(n64);
    auto col = detail::row_to_col_major_t_(detail::to_row_major_c128_(a), n, n);
    std::vector<int> ipiv(static_cast<std::size_t>(n));
    int info = 0;
    zgetrf_(&n, &n, col.data(), &n, ipiv.data(), &info);
    if (info != 0) ::pluss::throw_error("subsp::math::linalg::inverse: LU factorization failed");
    int lwork = -1;
    std::complex<double> wkopt{};
    zgetri_(&n, col.data(), &n, ipiv.data(), &wkopt, &lwork, &info);
    if (info != 0) {
      ::pluss::throw_error("subsp::math::linalg::inverse: LAPACK workspace query failed");
    }
    lwork = std::max(1, static_cast<int>(wkopt.real()));
    std::vector<std::complex<double>> work(static_cast<std::size_t>(lwork));
    zgetri_(&n, col.data(), &n, ipiv.data(), work.data(), &lwork, &info);
    if (info != 0) ::pluss::throw_error("subsp::math::linalg::inverse: singular matrix");
    auto row = detail::col_to_row_major_t_(col, n, n);
#else
    auto row = detail::inverse_gauss_t_(detail::to_row_major_c128_(a), n64);
#endif
    return detail::complex_matrix_from_row_major_(row, n64, n64, a.scalar_type());
  }
#if PLUSS_LINALG_LAPACK
  int n = static_cast<int>(n64);
  // The row-major buffer read as column-major is A^T. Its inverse, written column-major, is the row-major inverse of A,
  // so the factors are solved against the identity straight into the result and nothing is transposed.
  const auto src = detail::cpu_f64_contiguous_(a);
  const double* values = detail::f64_data_(src);
  std::vector<double> lu(values, values + static_cast<std::size_t>(n) * n);
  std::vector<int> ipiv(static_cast<std::size_t>(n));
  if (detail::lu_factor_(n, lu.data(), n, ipiv.data()) != 0) {
    ::pluss::throw_error("subsp::math::linalg::inverse: LU factorization failed");
  }
  Series out = pluss::series::empty({n64, n64}, detail::cpu_f64_cfg_());
  auto* x = reinterpret_cast<double*>(out.raw_data());
  std::fill_n(x, static_cast<std::size_t>(n) * n, 0.0);
  for (int i = 0; i < n; ++i) x[static_cast<std::size_t>(i) * n + i] = 1.0;
  detail::lu_solve_(n, n, lu.data(), n, ipiv.data(), x, n);
  return out;
#else
  const auto row = detail::to_row_major_f64_(a);
  return detail::matrix_from_row_major_(detail::inverse_gauss_(row, n64), n64, n64);
#endif
}

inline Series cholesky(const Series& a, bool upper = false) {
  detail::require_square_(a, "subsp::math::linalg::cholesky");
  const auto n64 = a.sizes()[0];
#if PLUSS_LINALG_LAPACK
  const detail::BlasThreads blas_threads(detail::blas_threads_for_(detail::Solver::Cholesky, n64));
#endif
#if PLUSS_LINALG_LAPACK
  int n = static_cast<int>(n64);
  if (detail::is_complex_(a)) {
    auto col = detail::row_to_col_major_t_(
        detail::to_row_major_c128_(a), n, n);
    char uplo = upper ? 'U' : 'L';
    int info = 0;
    zpotrf_(&uplo, &n, col.data(), &n, &info);
    if (info != 0) {
      ::pluss::throw_error(
          "subsp::math::linalg::cholesky: matrix is not Hermitian positive-definite");
    }
    for (int c = 0; c < n; ++c) {
      for (int r = 0; r < n; ++r) {
        const bool keep = upper ? (r <= c) : (r >= c);
        if (!keep) col[static_cast<std::size_t>(c * n + r)] = {};
      }
    }
    return detail::complex_matrix_from_row_major_(
        detail::col_to_row_major_t_(col, n, n), n, n, a.scalar_type());
  }
  // The row-major buffer read as column-major is A^T, and the factor wanted row-major is the transpose of the factor of
  // the other triangle read column-major. So the factor is made in place in the result, with the opposite triangle.
  const auto src = detail::cpu_f64_contiguous_(a);
  Series out = pluss::series::empty({n64, n64}, detail::cpu_f64_cfg_());
  auto* w = reinterpret_cast<double*>(out.raw_data());
  std::copy_n(detail::f64_data_(src), static_cast<std::size_t>(n) * n, w);
  if (detail::cholesky_factor_(!upper, n, w, n) != 0) {
    ::pluss::throw_error("subsp::math::linalg::cholesky: matrix is not SPD");
  }
  for (int r = 0; r < n; ++r) {
    double* line = w + static_cast<std::size_t>(r) * n;
    if (upper) std::fill(line, line + r, 0.0);
    else std::fill(line + r + 1, line + n, 0.0);
  }
  return out;
#else
  auto lower = detail::cholesky_lower_(detail::to_row_major_f64_(a), n64);
  if (upper) lower = detail::transpose_(lower, n64, n64);
  return detail::matrix_from_row_major_(lower, n64, n64);
#endif
}

inline Series logdet(const Series& a) {
  if (detail::is_complex_(a)) {
    const auto values = det(a).to(ScalarType::Complex128).host<std::complex<double>>();
    return detail::complex_scalar_from_value_(std::log(values.front()), a.scalar_type());
  }
  auto d = det(a).host<double>();
  const double v = d.empty() ? 0.0 : d[0];
  return detail::scalar_from_value_(std::log(v));
}

inline Series slogdet(const Series& a) {
  if (detail::is_complex_(a)) {
    const auto values = det(a).to(ScalarType::Complex128).host<std::complex<double>>();
    const std::complex<double> value = values.front();
    const double magnitude = std::abs(value);
    const std::complex<double> sign =
        magnitude == 0.0 ? std::complex<double>{} : value / magnitude;
    return detail::complex_vector_from_values_(
        {sign, {std::log(magnitude), 0.0}}, a.scalar_type());
  }
  auto d = det(a).host<double>();
  const double v = d.empty() ? 0.0 : d[0];
  const double s = (v > 0.0) ? 1.0 : (v < 0.0 ? -1.0 : 0.0);
  return detail::vector_from_values_({s, std::log(std::abs(v))});
}

inline Series matrix_power(const Series& a, std::int64_t n) {
  detail::require_square_(a, "subsp::math::linalg::matrix_power");
  const auto nn = a.sizes()[0];
  return detail::matrix_from_row_major_(detail::matrix_power_(detail::to_row_major_f64_(a), nn, n), nn, nn);
}

inline Series matrix_exp(const Series& a) {
  detail::require_square_(a, "subsp::math::linalg::matrix_exp");
  const auto n = a.sizes()[0];
  if (detail::is_complex_(a)) {
    return detail::complex_matrix_from_row_major_(
        detail::matrix_exp_t_(detail::to_row_major_c128_(a), n),
        n,
        n,
        a.scalar_type());
  }
  return detail::matrix_from_row_major_(detail::matrix_exp_(detail::to_row_major_f64_(a), n), n, n);
}

inline Series pinverse(const Series& a, double rcond = 1e-12) {
  detail::require_2d_(a, "subsp::math::linalg::pinverse");
  if (!std::isfinite(rcond) || rcond < 0.0) {
    ::pluss::throw_error("subsp::math::linalg::pinverse: rcond must be finite and non-negative");
  }
  const auto m = a.sizes()[0];
  const auto n = a.sizes()[1];
  const auto decomposition = svd(a, /*full_matrices=*/false);
  const auto u = detail::flat_f64_(decomposition.U);
  const auto singular = detail::flat_f64_(decomposition.S);
  const auto vh = detail::flat_f64_(decomposition.Vh);
  const auto k = std::min(m, n);
  const double largest = singular.empty() ? 0.0 : singular.front();
  const double cutoff = rcond * largest;

  std::vector<double> out(static_cast<std::size_t>(n * m), 0.0);
  for (std::int64_t row = 0; row < n; ++row) {
    for (std::int64_t col = 0; col < m; ++col) {
      double value = 0.0;
      for (std::int64_t i = 0; i < k; ++i) {
        const double s = singular[static_cast<std::size_t>(i)];
        if (s > cutoff) {
          value += vh[static_cast<std::size_t>(i * n + row)]
              * (1.0 / s)
              * u[static_cast<std::size_t>(col * k + i)];
        }
      }
      out[static_cast<std::size_t>(row * m + col)] = value;
    }
  }
  return detail::matrix_from_row_major_(out, n, m);
}

inline Series triangular_solve(const Series& b, const Series& a, bool upper = true, bool unitriangular = false) {
  detail::require_square_(a, "subsp::math::linalg::triangular_solve");
  auto aa = a.to(pluss::pCPU, ScalarType::Float64).contiguous();
  auto bb = b.to(pluss::pCPU, ScalarType::Float64).contiguous();
  const auto n = aa.sizes()[0];
  std::int64_t nrhs = 1;
  if (bb.dim() == 1) {
    if (bb.sizes()[0] != n) ::pluss::throw_error("subsp::math::linalg::triangular_solve: rhs mismatch");
    const std::vector<std::int64_t> shape{n, 1};
    bb = bb.reshape(shape);
  } else {
    detail::require_2d_(bb, "subsp::math::linalg::triangular_solve");
    if (bb.sizes()[0] != n) ::pluss::throw_error("subsp::math::linalg::triangular_solve: rhs mismatch");
    nrhs = bb.sizes()[1];
  }
#if PLUSS_LINALG_LAPACK
  int ni = static_cast<int>(n);
  int nrhsi = static_cast<int>(nrhs);
  auto a_col = detail::row_to_col_major_(detail::flat_f64_(aa), n, n);
  auto b_col = detail::row_to_col_major_(detail::flat_f64_(bb), n, nrhs);
  char uplo = upper ? 'U' : 'L';
  char trans = 'N';
  char diag = unitriangular ? 'U' : 'N';
  int info = 0;
  dtrtrs_(&uplo, &trans, &diag, &ni, &nrhsi, a_col.data(), &ni, b_col.data(), &ni, &info);
  if (info != 0) ::pluss::throw_error("subsp::math::linalg::triangular_solve: LAPACK dtrtrs failed");
  return detail::matrix_from_row_major_(detail::col_to_row_major_(b_col, n, nrhs), n, nrhs);
#else
  const auto xr = detail::triangular_solve_(detail::flat_f64_(bb), detail::flat_f64_(aa), n, nrhs, upper, unitriangular);
  return detail::matrix_from_row_major_(xr, n, nrhs);
#endif
}

inline Series cholesky_solve(const Series& b, const Series& factor, bool upper = false) {
  detail::require_square_(factor, "subsp::math::linalg::cholesky_solve");
  auto l = factor.to(pluss::pCPU, ScalarType::Float64).contiguous();
  auto rhs = b.to(pluss::pCPU, ScalarType::Float64).contiguous();
  const auto n = l.sizes()[0];
  if (rhs.dim() != 2 || rhs.sizes()[0] != n) {
    ::pluss::throw_error("subsp::math::linalg::cholesky_solve: rhs must be 2D with matching first dim");
  }
  const auto nrhs = rhs.sizes()[1];
#if PLUSS_LINALG_LAPACK
  int ni = static_cast<int>(n);
  int nrhsi = static_cast<int>(nrhs);
  auto l_col = detail::row_to_col_major_(detail::flat_f64_(l), n, n);
  auto rhs_col = detail::row_to_col_major_(detail::flat_f64_(rhs), n, nrhs);
  char uplo = upper ? 'U' : 'L';
  int info = 0;
  dpotrs_(&uplo, &ni, &nrhsi, l_col.data(), &ni, rhs_col.data(), &ni, &info);
  if (info != 0) ::pluss::throw_error("subsp::math::linalg::cholesky_solve: LAPACK dpotrs failed");
  return detail::matrix_from_row_major_(detail::col_to_row_major_(rhs_col, n, nrhs), n, nrhs);
#else
  if (upper) l = l.transpose(0, 1).contiguous();
  const auto lrow = detail::flat_f64_(l);
  auto y = detail::triangular_solve_(detail::flat_f64_(rhs), lrow, n, nrhs, /*upper=*/false, /*unitriangular=*/false);
  auto x = detail::triangular_solve_(y, detail::transpose_(lrow, n, n), n, nrhs, /*upper=*/true, /*unitriangular=*/false);
  return detail::matrix_from_row_major_(x, n, nrhs);
#endif
}

inline Series cholesky_inverse(const Series& factor, bool upper = false) {
  detail::require_square_(factor, "subsp::math::linalg::cholesky_inverse");
  auto l = factor.to(pluss::pCPU, ScalarType::Float64).contiguous();
  const auto n = l.sizes()[0];
#if PLUSS_LINALG_LAPACK
  int ni = static_cast<int>(n);
  auto l_col = detail::row_to_col_major_(detail::flat_f64_(l), n, n);
  char uplo = upper ? 'U' : 'L';
  int info = 0;
  dpotri_(&uplo, &ni, l_col.data(), &ni, &info);
  if (info != 0) ::pluss::throw_error("subsp::math::linalg::cholesky_inverse: LAPACK dpotri failed");
  for (std::int64_t c = 0; c < n; ++c) {
    for (std::int64_t r = 0; r < n; ++r) {
      if (upper) {
        if (r > c) {
          l_col[static_cast<std::size_t>(c * n + r)] =
              l_col[static_cast<std::size_t>(r * n + c)];
        }
      } else if (r < c) {
        l_col[static_cast<std::size_t>(c * n + r)] =
            l_col[static_cast<std::size_t>(r * n + c)];
      }
    }
  }
  return detail::matrix_from_row_major_(detail::col_to_row_major_(l_col, n, n), n, n);
#else
  if (upper) l = l.transpose(0, 1).contiguous();
  const auto lr = detail::flat_f64_(l);
  auto a = detail::matmul_(lr, n, n, detail::transpose_(lr, n, n), n);
  return detail::matrix_from_row_major_(detail::inverse_gauss_(a, n), n, n);
#endif
}

inline Series lu_solve(const Series& b, const Series& lu) {
  detail::require_square_(lu, "subsp::math::linalg::lu_solve");
  const bool complex = detail::is_complex_(lu) || detail::is_complex_(b);
  const ScalarType complex_dtype =
      lu.scalar_type() == ScalarType::Complex128 ||
              b.scalar_type() == ScalarType::Complex128 ||
              lu.scalar_type() == ScalarType::Float64 ||
              b.scalar_type() == ScalarType::Float64
          ? ScalarType::Complex128
          : ScalarType::Complex64;
  const ScalarType work_dtype =
      complex ? ScalarType::Complex128 : ScalarType::Float64;
  auto a = lu.to(pluss::pCPU, work_dtype).contiguous();
  const auto n = a.sizes()[0];
  auto rhs = b.to(pluss::pCPU, work_dtype).contiguous();
  if (rhs.dim() == 1) {
    const std::vector<std::int64_t> shape{lu.sizes()[0], 1};
    rhs = rhs.reshape(shape);
  }
  detail::require_2d_(rhs, "subsp::math::linalg::lu_solve");
  if (rhs.sizes()[0] != lu.sizes()[0]) ::pluss::throw_error("subsp::math::linalg::lu_solve: rhs mismatch");
#if PLUSS_LINALG_LAPACK
  const auto nrhs = rhs.sizes()[1];
  int ni = static_cast<int>(n);
  int nrhsi = static_cast<int>(nrhs);
  const detail::BlasThreads blas_threads(detail::blas_threads_for_(detail::Solver::Solve, std::max<std::int64_t>(n, nrhs)));
  if (complex) {
    auto a_col =
        detail::row_to_col_major_t_(a.host<std::complex<double>>().array().data, n,
                                    n);
    auto b_col = detail::row_to_col_major_t_(
        rhs.host<std::complex<double>>().array().data, n, nrhs);
    std::vector<int> ipiv(static_cast<std::size_t>(n), 0);
    int info = 0;
    zgesv_(&ni, &nrhsi, a_col.data(), &ni, ipiv.data(), b_col.data(), &ni,
           &info);
    if (info < 0)
      ::pluss::throw_error("subsp::math::linalg::lu_solve: invalid LAPACK arg");
    if (info > 0)
      ::pluss::throw_error("subsp::math::linalg::lu_solve: singular matrix");
    return detail::complex_matrix_from_row_major_(
        detail::col_to_row_major_t_(b_col, n, nrhs), n, nrhs, complex_dtype);
  }
#if PLUSS_LINALG_BLOCKED
  // No transposition: the solve works on the row-major buffers read as their transposes.
  const double* a_values = detail::f64_data_(a);
  std::vector<double> factors(a_values, a_values + static_cast<std::size_t>(n) * n);
  Series solution = pluss::series::empty({n, nrhs}, detail::cpu_f64_cfg_());
  auto* x = reinterpret_cast<double*>(solution.raw_data());
  std::copy_n(detail::f64_data_(rhs), static_cast<std::size_t>(n) * nrhs, x);
  const int info = detail::solve_row_major_(ni, nrhsi, factors.data(), x);
  if (info < 0) ::pluss::throw_error("subsp::math::linalg::lu_solve: invalid LAPACK arg");
  if (info > 0) ::pluss::throw_error("subsp::math::linalg::lu_solve: singular matrix");
  return solution;
#else
  auto a_col = detail::row_to_col_major_(detail::flat_f64_(a), n, n);
  auto b_col = detail::row_to_col_major_(detail::flat_f64_(rhs), n, nrhs);
  std::vector<int> ipiv(static_cast<std::size_t>(n), 0);
  const int info = detail::lu_factor_(ni, a_col.data(), ni, ipiv.data());
  if (info < 0) ::pluss::throw_error("subsp::math::linalg::lu_solve: invalid LAPACK arg");
  if (info > 0) ::pluss::throw_error("subsp::math::linalg::lu_solve: singular matrix");
  detail::lu_solve_(ni, nrhsi, a_col.data(), ni, ipiv.data(), b_col.data(), ni);
  return detail::matrix_from_row_major_(detail::col_to_row_major_(b_col, n, nrhs), n, nrhs);
#endif
#else
  if (complex) {
    const auto rr = rhs.host<std::complex<double>>().array().data;
    const auto inv =
        detail::inverse_gauss_t_(a.host<std::complex<double>>().array().data, n);
    return detail::complex_matrix_from_row_major_(
        detail::matmul_t_(inv, n, n, rr, rhs.sizes()[1]), n, rhs.sizes()[1],
        complex_dtype);
  }
  const auto rr = detail::flat_f64_(rhs);
  auto inv = inverse(lu);
  auto invr = detail::flat_f64_(inv);
  const auto out = detail::matmul_(invr, n, n, rr, rhs.sizes()[1]);
  return detail::matrix_from_row_major_(out, lu.sizes()[0], rhs.sizes()[1]);
#endif
}

namespace detail {

// The portable decompositions as pluss values, in the types the LAPACK path returns. Used where there is no LAPACK.
template <class T>
inline portable::Matrix<T> to_portable_(const std::vector<T>& row, std::int64_t rows, std::int64_t cols) {
  portable::Matrix<T> out;
  out.rows = static_cast<std::size_t>(rows);
  out.cols = static_cast<std::size_t>(cols);
  out.values = row;
  return out;
}

inline Series from_portable_(const portable::Matrix<double>& m, ScalarType) {
  return matrix_from_row_major_(m.values, static_cast<std::int64_t>(m.rows), static_cast<std::int64_t>(m.cols));
}
inline Series from_portable_(const portable::Matrix<std::complex<double>>& m, ScalarType dtype) {
  return complex_matrix_from_row_major_(m.values, static_cast<std::int64_t>(m.rows),
                                        static_cast<std::int64_t>(m.cols), dtype);
}

inline QRResult qr_portable_(const Series& a, bool reduced) {
  const auto m = a.sizes()[0];
  const auto n = a.sizes()[1];
  const auto run = [&](const auto& row) {
    const auto factors = portable::qr(to_portable_(row, m, n), !reduced);
    return QRResult{from_portable_(factors.q, a.scalar_type()), from_portable_(factors.r, a.scalar_type())};
  };
  return is_complex_(a) ? run(to_row_major_c128_(a)) : run(to_row_major_f64_(a));
}

inline SVDResult svd_portable_(const Series& a, bool full_matrices) {
  const auto m = a.sizes()[0];
  const auto n = a.sizes()[1];
  const auto run = [&](const auto& row) {
    const auto factors = portable::svd(to_portable_(row, m, n), full_matrices);
    Series singular = vector_from_values_(factors.s);
    if (a.scalar_type() == ScalarType::Complex64) singular = singular.to(ScalarType::Float32);
    return SVDResult{from_portable_(factors.u, a.scalar_type()), std::move(singular),
                     from_portable_(factors.vh, a.scalar_type())};
  };
  return is_complex_(a) ? run(to_row_major_c128_(a)) : run(to_row_major_f64_(a));
}

// `a` has been checked to be [..., n, n]. Only the named triangle is read.
inline EighResult eigh_portable_(const Series& a, bool upper) {
  const auto n = a.size(-1);
  const std::int64_t area = n * n;
  const std::int64_t pages = a.numel() / area;
  const std::vector<std::int64_t> value_shape(a.sizes().begin(), a.sizes().end() - 1);
  const std::vector<std::int64_t> vector_shape(a.sizes().begin(), a.sizes().end());
  const ScalarType value_dtype =
      a.scalar_type() == ScalarType::Float32 || a.scalar_type() == ScalarType::Complex64 ? ScalarType::Float32
                                                                                          : ScalarType::Float64;
  const auto run = [&](const auto& row) {
    using T = typename std::decay_t<decltype(row)>::value_type;
    std::vector<double> values(static_cast<std::size_t>(pages * n), 0.0);
    std::vector<T> vectors(row.size());
    for (std::int64_t page = 0; page < pages; ++page) {
      portable::Matrix<T> full(static_cast<std::size_t>(n), static_cast<std::size_t>(n));
      for (std::int64_t r = 0; r < n; ++r) {
        for (std::int64_t c = 0; c <= r; ++c) {
          const T value = upper ? portable::conj_of(row[page * area + c * n + r]) : row[page * area + r * n + c];
          full(r, c) = r == c ? T{portable::real_of(value)} : value;
          full(c, r) = r == c ? full(r, c) : portable::conj_of(value);
        }
      }
      const auto found = portable::eigh(std::move(full));
      std::copy(found.values.begin(), found.values.end(), values.begin() + page * n);
      std::copy(found.vectors.values.begin(), found.vectors.values.end(), vectors.begin() + page * area);
    }
    return EighResult{
        pluss::make_series(values, value_shape, Config{}.with_dtype(value_dtype).with_platform(pluss::pCPU)),
        pluss::make_series(vectors, vector_shape, Config{}.with_dtype(a.scalar_type()).with_platform(pluss::pCPU))};
  };
  return is_complex_(a) ? run(to_row_major_c128_(a)) : run(to_row_major_f64_(a));
}

}  // namespace detail

// With want_q false only R is formed (the orthogonal factor is not generated) and Q is undefined.
inline QRResult qr(const Series& a, bool reduced = true, bool want_q = true) {
  detail::require_2d_(a, "subsp::math::linalg::qr");
#if PLUSS_LINALG_LAPACK
  int m = static_cast<int>(a.sizes()[0]);
  int n = static_cast<int>(a.sizes()[1]);
  int k = std::min(m, n);
  const detail::BlasThreads blas_threads(detail::blas_threads_for_(detail::Solver::Qr, std::max(m, n)));

  if (detail::is_complex_(a)) {
    auto col = detail::row_to_col_major_t_(
        detail::to_row_major_c128_(a), m, n);
    std::vector<std::complex<double>> tau(static_cast<std::size_t>(k));
    int info = 0;
    int lwork = -1;
    std::complex<double> wkopt{};
    zgeqrf_(&m, &n, col.data(), &m, tau.data(), &wkopt, &lwork, &info);
    if (info != 0) {
      ::pluss::throw_error("subsp::math::linalg::qr: zgeqrf workspace query failed");
    }
    lwork = std::max(1, static_cast<int>(wkopt.real()));
    std::vector<std::complex<double>> work(static_cast<std::size_t>(lwork));
    zgeqrf_(&m, &n, col.data(), &m, tau.data(), work.data(), &lwork, &info);
    if (info != 0) ::pluss::throw_error("subsp::math::linalg::qr: zgeqrf failed");
    if (!want_q) {
      const int r_rows_only = reduced ? k : m;
      std::vector<std::complex<double>> r_only(static_cast<std::size_t>(r_rows_only * n));
      for (int r = 0; r < r_rows_only; ++r) {
        for (int c = r; c < n; ++c) {
          r_only[static_cast<std::size_t>(r * n + c)] = col[static_cast<std::size_t>(c * m + r)];
        }
      }
      return QRResult{pluss::series::undefined(),
                      detail::complex_matrix_from_row_major_(r_only, r_rows_only, n, a.scalar_type())};
    }

    const int q_cols = reduced ? k : m;
    std::vector<std::complex<double>> qcol(static_cast<std::size_t>(m * q_cols));
    for (int c = 0; c < q_cols; ++c) {
      for (int r = 0; r < m; ++r) {
        if (c < n) {
          qcol[static_cast<std::size_t>(c * m + r)] =
              col[static_cast<std::size_t>(c * m + r)];
        } else if (r == c) {
          qcol[static_cast<std::size_t>(c * m + r)] = {1.0, 0.0};
        }
      }
    }
    lwork = -1;
    wkopt = {};
    zungqr_(&m, &q_cols, &k, qcol.data(), &m, tau.data(), &wkopt, &lwork, &info);
    if (info != 0) {
      ::pluss::throw_error("subsp::math::linalg::qr: zungqr workspace query failed");
    }
    lwork = std::max(1, static_cast<int>(wkopt.real()));
    work.assign(static_cast<std::size_t>(lwork), {});
    zungqr_(&m, &q_cols, &k, qcol.data(), &m, tau.data(), work.data(), &lwork, &info);
    if (info != 0) ::pluss::throw_error("subsp::math::linalg::qr: zungqr failed");

    const int r_rows = reduced ? k : m;
    std::vector<std::complex<double>> rrow(static_cast<std::size_t>(r_rows * n));
    for (int r = 0; r < r_rows; ++r) {
      for (int c = r; c < n; ++c) {
        rrow[static_cast<std::size_t>(r * n + c)] =
            col[static_cast<std::size_t>(c * m + r)];
      }
    }
    return QRResult{
        detail::complex_matrix_from_row_major_(
            detail::col_to_row_major_t_(qcol, m, q_cols),
            m, q_cols, a.scalar_type()),
        detail::complex_matrix_from_row_major_(
            rrow, r_rows, n, a.scalar_type())};
  }

  const auto src = detail::cpu_f64_contiguous_(a);
  auto col = detail::transpose_tiled_(detail::f64_data_(src), m, n);  // column-major copy, one pass
  std::vector<double> tau(static_cast<std::size_t>(k));
  int info = detail::qr_factor_(m, n, col.data(), m, tau.data());
  if (info != 0) ::pluss::throw_error("subsp::math::linalg::qr: geqrf failed");
  if (!want_q) {
    // R straight into the result, in tiles so that the column-major source is read along its columns.
    const int r_rows_only = reduced ? k : m;
    Series r_series = pluss::series::empty({static_cast<std::int64_t>(r_rows_only), static_cast<std::int64_t>(n)},
                                           detail::cpu_f64_cfg_());
    auto* r_out = reinterpret_cast<double*>(r_series.raw_data());
    std::fill_n(r_out, static_cast<std::size_t>(r_rows_only) * n, 0.0);
    constexpr int tile = 32;
    for (int r0 = 0; r0 < r_rows_only; r0 += tile) {
      const int r1 = std::min(r_rows_only, r0 + tile);
      for (int c0 = r0; c0 < n; c0 += tile) {
        const int c1 = std::min(n, c0 + tile);
        for (int r = r0; r < r1; ++r) {
          for (int c = std::max(c0, r); c < c1; ++c) {
            r_out[static_cast<std::size_t>(r) * n + c] = col[static_cast<std::size_t>(c) * m + r];
          }
        }
      }
    }
    return QRResult{pluss::series::undefined(), r_series};
  }

  int q_cols = reduced ? k : m;
  std::vector<double> qcol(static_cast<std::size_t>(m * q_cols), 0.0);
  for (int c = 0; c < q_cols; ++c) {
    for (int r = 0; r < m; ++r) {
      if (c < n) qcol[static_cast<std::size_t>(c * m + r)] = col[static_cast<std::size_t>(c * m + r)];
      else qcol[static_cast<std::size_t>(c * m + r)] = (r == c) ? 1.0 : 0.0;
    }
  }
  int lwork = -1;
  double wkopt = 0.0;
  dorgqr_(&m, &q_cols, &k, qcol.data(), &m, tau.data(), &wkopt, &lwork, &info);
  if (info != 0) ::pluss::throw_error("subsp::math::linalg::qr: orgqr workspace query failed");
  lwork = std::max(1, static_cast<int>(wkopt));
  std::vector<double> work(static_cast<std::size_t>(lwork), 0.0);
  dorgqr_(&m, &q_cols, &k, qcol.data(), &m, tau.data(), work.data(), &lwork, &info);
  if (info != 0) ::pluss::throw_error("subsp::math::linalg::qr: orgqr failed");

  int r_rows = reduced ? k : m;
  std::vector<double> rrow(static_cast<std::size_t>(r_rows * n), 0.0);
  for (int r = 0; r < r_rows; ++r) {
    for (int c = r; c < n; ++c) {
      rrow[static_cast<std::size_t>(r * n + c)] = col[static_cast<std::size_t>(c * m + r)];
    }
  }
  return QRResult{
      detail::matrix_from_row_major_(detail::col_to_row_major_(qcol, m, q_cols), m, q_cols),
      detail::matrix_from_row_major_(rrow, r_rows, n)};
#else
  (void)want_q;
  return detail::qr_portable_(a, reduced);
#endif
}

namespace detail {

#if PLUSS_LINALG_LAPACK
// Divide-and-conquer SVD (gesdd). job is 'A' (full U and Vh), 'S' (the first min(m, n) columns and
// rows) or 'N' (the singular values only, no U or Vh are formed).
inline SVDResult svd_lapack_(const Series& a, char job) {
  int m = static_cast<int>(a.sizes()[0]);
  int n = static_cast<int>(a.sizes()[1]);
  const int k = std::min(m, n);
  const BlasThreads blas_threads(blas_threads_for_(Solver::Eigen, std::max(m, n)));
  const int u_cols = job == 'A' ? m : (job == 'S' ? k : 0);
  const int vt_rows = job == 'A' ? n : (job == 'S' ? k : 0);
  const int ldu = std::max(1, m);
  const int ldvt = job == 'A' ? std::max(1, n) : (job == 'S' ? std::max(1, k) : 1);
  std::vector<int> iwork(static_cast<std::size_t>(std::max(1, 8 * k)));
  int info = 0;
  int lwork = -1;

  if (is_complex_(a)) {
    auto col = row_to_col_major_t_(to_row_major_c128_(a), m, n);
    std::vector<double> s(static_cast<std::size_t>(std::max(1, k)));
    std::vector<std::complex<double>> ucol(static_cast<std::size_t>(std::max(1, m * u_cols)));
    std::vector<std::complex<double>> vtcol(static_cast<std::size_t>(std::max(1, ldvt * n)));
    const long long mn = k;
    const long long mx = std::max(m, n);
    const long long lrwork =
        job == 'N' ? 7 * mn : mn * std::max<long long>(5 * mn + 7, 2 * mx + 2 * mn + 1);
    std::vector<double> rwork(static_cast<std::size_t>(std::max<long long>(1, lrwork)));
    std::complex<double> wkopt{};
    zgesdd_(&job, &m, &n, col.data(), &m, s.data(), ucol.data(), &ldu, vtcol.data(), &ldvt, &wkopt, &lwork,
            rwork.data(), iwork.data(), &info);
    if (info != 0) ::pluss::throw_error("subsp::math::linalg::svd: zgesdd workspace query failed");
    lwork = std::max(1, static_cast<int>(wkopt.real()));
    std::vector<std::complex<double>> work(static_cast<std::size_t>(lwork));
    zgesdd_(&job, &m, &n, col.data(), &m, s.data(), ucol.data(), &ldu, vtcol.data(), &ldvt, work.data(), &lwork,
            rwork.data(), iwork.data(), &info);
    if (info != 0) ::pluss::throw_error("subsp::math::linalg::svd: zgesdd failed");

    const ScalarType real_dtype =
        a.scalar_type() == ScalarType::Complex64 ? ScalarType::Float32 : ScalarType::Float64;
    s.resize(static_cast<std::size_t>(k));
    Series singular = vector_from_values_(s);
    if (real_dtype == ScalarType::Float32) singular = singular.to(real_dtype);
    if (job == 'N') return SVDResult{pluss::series::undefined(), std::move(singular), pluss::series::undefined()};
    ucol.resize(static_cast<std::size_t>(m * u_cols));
    vtcol.resize(static_cast<std::size_t>(ldvt * n));
    return SVDResult{
        complex_matrix_from_row_major_(col_to_row_major_t_(ucol, m, u_cols), m, u_cols, a.scalar_type()),
        std::move(singular),
        complex_matrix_from_row_major_(col_to_row_major_t_(vtcol, vt_rows, n), vt_rows, n, a.scalar_type())};
  }

  auto row = to_row_major_f64_(a);
  auto col = row_to_col_major_(row, m, n);
  std::vector<double> s(static_cast<std::size_t>(std::max(1, k)), 0.0);
  std::vector<double> ucol(static_cast<std::size_t>(std::max(1, m * u_cols)), 0.0);
  std::vector<double> vtcol(static_cast<std::size_t>(std::max(1, ldvt * n)), 0.0);
  double wkopt = 0.0;
  dgesdd_(&job, &m, &n, col.data(), &m, s.data(), ucol.data(), &ldu, vtcol.data(), &ldvt, &wkopt, &lwork,
          iwork.data(), &info);
  if (info != 0) ::pluss::throw_error("subsp::math::linalg::svd: workspace query failed");
  lwork = std::max(1, static_cast<int>(wkopt));
  std::vector<double> work(static_cast<std::size_t>(lwork), 0.0);
  dgesdd_(&job, &m, &n, col.data(), &m, s.data(), ucol.data(), &ldu, vtcol.data(), &ldvt, work.data(), &lwork,
          iwork.data(), &info);
  if (info != 0) ::pluss::throw_error("subsp::math::linalg::svd: dgesdd failed");
  s.resize(static_cast<std::size_t>(k));
  if (job == 'N') return SVDResult{pluss::series::undefined(), vector_from_values_(s), pluss::series::undefined()};
  ucol.resize(static_cast<std::size_t>(m * u_cols));
  vtcol.resize(static_cast<std::size_t>(ldvt * n));
  return SVDResult{
      matrix_from_row_major_(col_to_row_major_(ucol, m, u_cols), m, u_cols),
      vector_from_values_(s),
      matrix_from_row_major_(col_to_row_major_(vtcol, vt_rows, n), vt_rows, n)};
}
#endif

// Symmetric / Hermitian eigendecomposition on the trailing matrix axes. Eigenvalues ascending,
// eigenvectors are columns. With want_vectors false only the eigenvalues are computed and the
// returned eigenvectors are undefined.
inline EighResult eigh_dispatch_(const Series& a, bool upper, bool want_vectors) {
  if (!a.defined() || a.dim() < 2 || a.size(-2) != a.size(-1)) {
    ::pluss::throw_error("subsp::math::linalg::eigh: expected shape [..., n, n]");
  }
  if (!a.dtype().is_floating() && !a.dtype().is_complex()) {
    ::pluss::throw_error("subsp::math::linalg::eigh: expected floating or complex values");
  }
  const auto n64 = a.size(-1);
  if (n64 == 0) {
    ::pluss::throw_error("subsp::math::linalg::eigh: matrix extent must be positive");
  }
#if PLUSS_LINALG_LAPACK
  int n = static_cast<int>(n64);
  if (static_cast<std::int64_t>(n) != n64) {
    ::pluss::throw_error("subsp::math::linalg::eigh: matrix extent exceeds LAPACK integer range");
  }
  const BlasThreads blas_threads(blas_threads_for_(Solver::Eigen, n64));
  const std::int64_t matrix_size = n64 * n64;
  const std::int64_t batch_count = a.numel() / matrix_size;
  std::vector<std::int64_t> value_shape(a.sizes().begin(), a.sizes().end() - 1);
  std::vector<std::int64_t> vector_shape(a.sizes().begin(), a.sizes().end());
  const ScalarType value_dtype =
      a.scalar_type() == ScalarType::Float32 || a.scalar_type() == ScalarType::Complex64 ? ScalarType::Float32
                                                                                         : ScalarType::Float64;
  const char jobz = want_vectors ? 'V' : 'N';
  const char uplo = upper ? 'U' : 'L';
  std::vector<double> eigenvalues(static_cast<std::size_t>(batch_count * n64), 0.0);

  if (is_complex_(a)) {
    const auto row = to_row_major_c128_(a);
    std::vector<std::complex<double>> vectors(want_vectors ? row.size() : 0);
    std::vector<lapack_complex> col(static_cast<std::size_t>(matrix_size));
    std::vector<double> page_values(static_cast<std::size_t>(n), 0.0);
    int lwork = -1;
    int lrwork = -1;
    int liwork = -1;
    lapack_complex wkopt{};
    double rwkopt = 0.0;
    int iwkopt = 0;
    int info = 0;
    zheevd_(&jobz, &uplo, &n, col.data(), &n, page_values.data(), &wkopt, &lwork, &rwkopt, &lrwork, &iwkopt,
            &liwork, &info);
    if (info != 0) ::pluss::throw_error("subsp::math::linalg::eigh: zheevd workspace query failed");
    lwork = std::max(1, static_cast<int>(wkopt.real()));
    lrwork = std::max(1, static_cast<int>(rwkopt));
    liwork = std::max(1, iwkopt);
    std::vector<lapack_complex> work(static_cast<std::size_t>(lwork));
    std::vector<double> rwork(static_cast<std::size_t>(lrwork));
    std::vector<int> iwork(static_cast<std::size_t>(liwork));

    for (std::int64_t page = 0; page < batch_count; ++page) {
      const std::size_t offset = static_cast<std::size_t>(page * matrix_size);
      for (std::int64_t r = 0; r < n64; ++r) {
        for (std::int64_t c = 0; c < n64; ++c) {
          col[static_cast<std::size_t>(c * n64 + r)] = row[offset + static_cast<std::size_t>(r * n64 + c)];
        }
      }
      info = 0;
      zheevd_(&jobz, &uplo, &n, col.data(), &n, page_values.data(), work.data(), &lwork, rwork.data(), &lrwork,
              iwork.data(), &liwork, &info);
      if (info != 0) ::pluss::throw_error("subsp::math::linalg::eigh: zheevd failed to converge");
      std::copy(page_values.begin(), page_values.end(), eigenvalues.begin() + page * n64);
      if (!want_vectors) continue;
      for (std::int64_t r = 0; r < n64; ++r) {
        for (std::int64_t c = 0; c < n64; ++c) {
          vectors[offset + static_cast<std::size_t>(r * n64 + c)] = col[static_cast<std::size_t>(c * n64 + r)];
        }
      }
    }
    Series values = pluss::make_series(eigenvalues, value_shape,
                                       Config{}.with_dtype(value_dtype).with_platform(pluss::pCPU));
    if (!want_vectors) return EighResult{std::move(values), pluss::series::undefined()};
    Series basis = pluss::make_series(vectors, vector_shape,
                                      Config{}.with_dtype(a.scalar_type()).with_platform(pluss::pCPU));
    return EighResult{std::move(values), std::move(basis)};
  }

  const auto row = to_row_major_f64_(a);
  std::vector<double> vectors(want_vectors ? row.size() : 0, 0.0);
  std::vector<double> col(static_cast<std::size_t>(matrix_size), 0.0);
  std::vector<double> page_values(static_cast<std::size_t>(n), 0.0);
  int lwork = -1;
  int liwork = -1;
  double wkopt = 0.0;
  int iwkopt = 0;
  int info = 0;
  dsyevd_(&jobz, &uplo, &n, col.data(), &n, page_values.data(), &wkopt, &lwork, &iwkopt, &liwork, &info);
  if (info != 0) ::pluss::throw_error("subsp::math::linalg::eigh: dsyevd workspace query failed");
  lwork = std::max(1, static_cast<int>(wkopt));
  liwork = std::max(1, iwkopt);
  std::vector<double> work(static_cast<std::size_t>(lwork), 0.0);
  std::vector<int> iwork(static_cast<std::size_t>(liwork), 0);

  for (std::int64_t page = 0; page < batch_count; ++page) {
    const std::size_t offset = static_cast<std::size_t>(page * matrix_size);
    for (std::int64_t r = 0; r < n64; ++r) {
      for (std::int64_t c = 0; c < n64; ++c) {
        col[static_cast<std::size_t>(c * n64 + r)] = row[offset + static_cast<std::size_t>(r * n64 + c)];
      }
    }
    info = 0;
    dsyevd_(&jobz, &uplo, &n, col.data(), &n, page_values.data(), work.data(), &lwork, iwork.data(), &liwork,
            &info);
    if (info != 0) ::pluss::throw_error("subsp::math::linalg::eigh: dsyevd failed to converge");
    std::copy(page_values.begin(), page_values.end(), eigenvalues.begin() + page * n64);
    if (!want_vectors) continue;
    for (std::int64_t r = 0; r < n64; ++r) {
      for (std::int64_t c = 0; c < n64; ++c) {
        vectors[offset + static_cast<std::size_t>(r * n64 + c)] = col[static_cast<std::size_t>(c * n64 + r)];
      }
    }
  }
  Series values = pluss::make_series(eigenvalues, value_shape,
                                     Config{}.with_dtype(value_dtype).with_platform(pluss::pCPU));
  if (!want_vectors) return EighResult{std::move(values), pluss::series::undefined()};
  Series basis = pluss::make_series(vectors, vector_shape,
                                    Config{}.with_dtype(a.scalar_type()).with_platform(pluss::pCPU));
  return EighResult{std::move(values), std::move(basis)};
#else
  auto out = eigh_portable_(a, upper);
  if (!want_vectors) out.eigenvectors = pluss::series::undefined();
  return out;
#endif
}

}  // namespace detail

inline SVDResult svd(const Series& a, bool full_matrices = true) {
  detail::require_2d_(a, "subsp::math::linalg::svd");
#if PLUSS_LINALG_LAPACK
  return detail::svd_lapack_(a, full_matrices ? 'A' : 'S');
#else
  return detail::svd_portable_(a, full_matrices);
#endif
}

// The singular values alone, in the dtype svd(a).S has. No U or Vh is formed, so this costs a small
// fraction of the full decomposition.
inline Series svd_values(const Series& a) {
  detail::require_2d_(a, "subsp::math::linalg::svd_values");
#if PLUSS_LINALG_LAPACK
  return detail::svd_lapack_(a, 'N').S;
#else
  return detail::svd_portable_(a, /*full_matrices=*/false).S;
#endif
}

// Batched symmetric/Hermitian eigendecomposition on the trailing matrix axes.
// Eigenvalues are ascending and eigenvectors are columns.  LAPACK operates on
// one matrix at a time, but input/output storage is transferred once per batch.
inline EighResult eigh(const Series& a, bool upper = false) { return detail::eigh_dispatch_(a, upper, true); }

// The eigenvalues alone (ascending), without forming the eigenvectors.
inline Series eigvalsh_values(const Series& a, bool upper = false) {
  return detail::eigh_dispatch_(a, upper, false).eigenvalues;
}

}  // namespace pluss::subsp::math::linalg
