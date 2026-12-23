#include <catch2/catch_test_macros.hpp>
#include <pluss/pluss.h>
#include <pluss/subsp/linearalg/linearalg.h>
#include <pluss/tils/kit/output.h>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

using pluss::codem::Series;
using pluss::codem::ScalarType;



TEST_CASE("sum/mean dim reductions", "[reduce]") {
  Series x = pluss::series::arange(0, 6, 1, ScalarType::Float32).view(std::vector<std::int64_t>{2,3});
  auto s0 = x.sum(0);
  REQUIRE(s0.dim() == 1);
  auto* p0 = reinterpret_cast<const float*>(s0.raw_data());
  REQUIRE(p0[0] == 3.0f);

  auto s1 = x.sum(1);
  auto* p1 = reinterpret_cast<const float*>(s1.raw_data());
  REQUIRE(p1[0] == 3.0f);

  auto m1 = x.mean(1);
  auto* pm = reinterpret_cast<const float*>(m1.raw_data());
  REQUIRE(pm[0] == 1.0f);
}

TEST_CASE("amax and amin of long and wide Float64 and Float32 arrays: values, NaN, signed extremes, shapes", "[reductions][extrema]") {
  // one long run (cut into blocks that run on several cores) and many runs (shared among the cores)
  const std::int64_t n = 700001;
  std::vector<double> v(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) v[static_cast<std::size_t>(i)] = std::sin(0.001 * static_cast<double>(i)) * 1000.0;
  v[345678] = 2000.5;
  v[600001] = -3000.25;
  Series x = pluss::series::make(v);
  REQUIRE(x.amax().item<double>() == 2000.5);
  REQUIRE(x.amin().item<double>() == -3000.25);
  REQUIRE(x.to(ScalarType::Float32).amax().item<float>() == 2000.5f);
  REQUIRE(x.to(ScalarType::Float32).amin().item<float>() == -3000.25f);
  // a NaN anywhere (first, middle of a block, last) gives NaN; an infinity is the extreme
  for (std::int64_t at : {std::int64_t{0}, std::int64_t{131071}, std::int64_t{131072}, n - 1}) {
    auto w = v;
    w[static_cast<std::size_t>(at)] = std::nan("");
    Series y = pluss::series::make(w);
    REQUIRE(std::isnan(y.amax().item<double>()));
    REQUIRE(std::isnan(y.amin().item<double>()));
  }
  auto w = v;
  w[1000] = std::numeric_limits<double>::infinity();
  w[2000] = -std::numeric_limits<double>::infinity();
  Series z = pluss::series::make(w);
  REQUIRE(z.amax().item<double>() == std::numeric_limits<double>::infinity());
  REQUIRE(z.amin().item<double>() == -std::numeric_limits<double>::infinity());
  // many runs: rows of a matrix, reduced over the last and over the first axis
  const std::int64_t rows = 2001, cols = 257;
  Series m = x.slice(0, 0, rows * cols, 1).reshape({rows, cols});
  Series row_max = m.amax(1), col_min = m.amin(0);
  REQUIRE(row_max.size(0) == rows);
  REQUIRE(col_min.size(0) == cols);
  for (std::int64_t r : {std::int64_t{0}, std::int64_t{1000}, rows - 1}) {
    double expect = -std::numeric_limits<double>::infinity();
    for (std::int64_t c = 0; c < cols; ++c) expect = std::max(expect, v[static_cast<std::size_t>(r * cols + c)]);
    REQUIRE(row_max.select(0, r).item<double>() == expect);
  }
  for (std::int64_t c : {std::int64_t{0}, std::int64_t{100}, cols - 1}) {
    double expect = std::numeric_limits<double>::infinity();
    for (std::int64_t r = 0; r < rows; ++r) expect = std::min(expect, v[static_cast<std::size_t>(r * cols + c)]);
    REQUIRE(col_min.select(0, c).item<double>() == expect);
  }
  REQUIRE(m.amax().item<double>() == *std::max_element(v.begin(), v.begin() + rows * cols));
}

TEST_CASE("matrix_exp of a batch of complex matrices equals each matrix on its own, and exp of a skew-Hermitian matrix is unitary", "[linalg][matrix_exp]") {
  const std::int64_t batch = 7, n = 9;
  std::vector<double> re(static_cast<std::size_t>(batch * n * n)), im(re.size());
  for (std::size_t i = 0; i < re.size(); ++i) {
    re[i] = std::sin(0.37 * static_cast<double>(i) + 0.1) * 1.3;
    im[i] = std::cos(0.91 * static_cast<double>(i)) * 0.8;
  }
  const Series z = pluss::series::complex(pluss::series::make(re).reshape({batch, n, n}), pluss::series::make(im).reshape({batch, n, n}));
  const Series all = pluss::subsp::linearalg::matrix_exp(z);
  REQUIRE(all.size(0) == batch);
  for (std::int64_t b = 0; b < batch; ++b) {
    const Series one = pluss::subsp::linearalg::matrix_exp(z.select(0, b).contiguous());
    REQUIRE(all.select(0, b).sub(one).abs().amax().item<double>() == 0.0);
  }
  // exp(i H) with H Hermitian: U U^dagger = 1
  const Series h = z.add(z.transpose(-1, -2).conj()).mul(0.5);
  const Series u = pluss::subsp::linearalg::matrix_exp(h.mul(pluss::series::complex(pluss::series::zeros({}, ScalarType::Float64), pluss::series::ones({}, ScalarType::Float64))));
  const Series product = u.matmul(u.transpose(-1, -2).conj());
  const Series identity = pluss::series::eye(n, ScalarType::Float64);
  REQUIRE(product.real().sub(identity).abs().amax().item<double>() < 1e-12);
  REQUIRE(product.imag().abs().amax().item<double>() < 1e-12);
}

TEST_CASE("OutputEngine prints a Series with the print options", "[output][series]") {
  const auto render = [](const pluss::Series &s, bool fixed3) {
    std::ostringstream os;
    pluss::tils::OutputEngine out(os);
    if (fixed3) out.print_defaults(pluss::tils::PrintOptions{}.fixed(3));
    out.write(s);
    return os.str();
  };
  const auto v = pluss::series::make(std::vector<double>{1.0, 2.5, 4.0});
  CHECK(render(v, true) == "[1.000, 2.500, 4.000]");
  CHECK(render(v.reshape({3, 1}), true) == "[[1.000], [2.500], [4.000]]");
  CHECK(render(v.sum(), true) == "7.500");
  CHECK(render(pluss::series::arange(0, 400, 1, pluss::ScalarType::Int64), false).find("...") == std::string::npos);
  const auto z = pluss::series::make(std::vector<double>{1.0, -2.0}).to(pluss::ScalarType::Complex128);
  CHECK(render(z, true) == "[(1.000+0.000j), (-2.000+0.000j)]");
}
