// Regression tests for the Series correctness pass: results follow ATen's dtype and edge-value rules.
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <pluss/pluss.h>

#include <cmath>
#include <string>
#include <cstdint>
#include <limits>
#include <vector>

using Catch::Matchers::WithinAbs;

TEST_CASE("series parity: float functions of integers return float32", "[series][parity]") {
  const auto x = pluss::make_series(std::vector<std::int64_t>{1, 4, 9}, {3});
  CHECK(std::string(x.sqrt().dtype().name) == "float32");
  CHECK(std::string(x.erf().dtype().name) == "float32");
  CHECK(std::string(x.log10().dtype().name) == "float32");
  CHECK_THAT(x.sqrt().host<float>()[2], WithinAbs(3.0, 1e-6));
}

TEST_CASE("series parity: frac, angle, copysign and signed zero", "[series][parity]") {
  const auto v = pluss::make_series(std::vector<double>{-2.5, 2.5, -0.0}, {3});
  const auto f = v.frac().host<double>();
  CHECK_THAT(f[0], WithinAbs(-0.5, 1e-15));
  CHECK_THAT(f[1], WithinAbs(0.5, 1e-15));
  const auto a = v.angle().host<double>();
  CHECK_THAT(a[0], WithinAbs(M_PI, 1e-15));
  CHECK(a[2] == 0.0);  // -0.0 is not negative
  const auto one = pluss::make_series(std::vector<double>{1.0, 1.0}, {2});
  const auto s = pluss::make_series(std::vector<double>{-0.0, 0.0}, {2});
  const auto c = one.copysign(s).host<double>();
  CHECK(c[0] == -1.0);
  CHECK(c[1] == 1.0);
}

TEST_CASE("series parity: integer reductions and powers keep integer dtypes", "[series][parity]") {
  const auto i = pluss::make_series(std::vector<std::int32_t>{1, 2, 3, 4}, {2, 2});
  CHECK(std::string(i.sum(0, false).dtype().name) == "int64");
  CHECK(std::string(i.cumsum(1, false).dtype().name) == "int64");
  const auto base = pluss::make_series(std::vector<std::int64_t>{2, 1, -1, 3}, {4});
  const auto exp = pluss::make_series(std::vector<std::int64_t>{-1, -5, 3, 2}, {4});
  const auto p = base.pow(exp);
  CHECK(std::string(p.dtype().name) == "int64");  // the dtype does not depend on the exponent values
  const auto h = p.host<std::int64_t>();
  CHECK(h[0] == 0);
  CHECK(h[1] == 1);
  CHECK(h[2] == -1);
  CHECK(h[3] == 9);
}

TEST_CASE("series parity: var and std of one element and wide float32 values", "[series][parity]") {
  const auto one = pluss::make_series(std::vector<float>{3.0f}, {1});
  CHECK(std::isnan(one.var(true).item<float>()));
  CHECK(one.var(false).item<float>() == 0.0f);
  const auto big = pluss::make_series(std::vector<float>{1e30f, -1e30f, 1e30f, -1e30f}, {4});
  const float sd = big.std(false).item<float>();
  CHECK(std::isfinite(sd));
  CHECK_THAT(sd, WithinAbs(1e30, 1e25));
  const auto zero_d = pluss::make_series(std::vector<float>{2.0f, 3.0f}, {2}).sum();
  REQUIRE(zero_d.dim() == 0);
  CHECK(zero_d.cumsum(0, false).dim() == 0);
}

TEST_CASE("series parity: scalar floor_divide keeps float32 and igamma(0, x) is 1", "[series][parity]") {
  const auto x = pluss::make_series(std::vector<float>{7.0f, -7.0f}, {2});
  const auto q = x.floor_divide(2.0);
  CHECK(std::string(q.dtype().name) == "float32");
  CHECK(q.host<float>()[1] == -4.0f);
  const auto a = pluss::make_series(std::vector<double>{0.0}, {1});
  const auto xv = pluss::make_series(std::vector<double>{2.0}, {1});
  CHECK_THAT(a.igamma(xv).host<double>()[0], WithinAbs(1.0, 1e-12));
}

TEST_CASE("series parity: lcm of wrapping products is non-negative", "[series][parity]") {
  const auto a = pluss::make_series(std::vector<std::int64_t>{4, -6, 0}, {3});
  const auto b = pluss::make_series(std::vector<std::int64_t>{6, 4, 5}, {3});
  const auto h = a.lcm(b).host<std::int64_t>();
  CHECK(h[0] == 12);
  CHECK(h[1] == 12);
  CHECK(h[2] == 0);
}

TEST_CASE("series parity: where covers contiguous, scalar and broadcast operands", "[series][parity][where]") {
  const auto x = pluss::make_series(std::vector<float>{1, -2, 3, -4, 5, -6}, {2, 3});
  const auto y = pluss::make_series(std::vector<float>{10, 20, 30, 40, 50, 60}, {2, 3});
  const auto cond = x.gt(0.0);
  const auto same = x.where(cond, y).host<float>();
  CHECK(same == std::vector<float>{1, 20, 3, 40, 5, 60});
  const auto row = pluss::make_series(std::vector<float>{7, 8, 9}, {3});
  CHECK(x.where(cond, row).host<float>() == std::vector<float>{1, 8, 3, 7, 5, 9});
  const auto one = pluss::make_series(std::vector<float>{0.5f}, {1}).sum();  // rank 0
  CHECK(x.where(cond, one).host<float>() == std::vector<float>{1, 0.5f, 3, 0.5f, 5, 0.5f});
  const auto big = pluss::series::arange(0.0, 1.5e6, 1.0);
  const auto picked = big.where(big.remainder(2.0).eq(0.0), big.neg()).host<double>();
  CHECK(picked[10] == 10.0);
  CHECK(picked[11] == -11.0);
  CHECK(picked.back() == -(1.5e6 - 1.0));
}

TEST_CASE("series parity: lerp, threshold and hardshrink follow ATen at the edges", "[series][parity]") {
  const float inf = std::numeric_limits<float>::infinity();
  const auto a = pluss::make_series(std::vector<float>{-inf, 1.0f}, {2});
  const auto b = pluss::make_series(std::vector<float>{2.0f, 3.0f}, {2});
  const auto l = a.lerp(b, 1.0).host<float>();
  CHECK(std::isnan(l[0]));  // -inf start: (b - a) * 0 is NaN in ATen's form too
  CHECK(l[1] == 3.0f);       // weight 1 gives exactly the end point
  CHECK(a.lerp(b, 0.75).host<float>()[1] == 2.5f);
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const auto n = pluss::make_series(std::vector<float>{nan, 0.1f, 2.0f}, {3});
  CHECK(std::isnan(n.threshold(0.5, -2.0).host<float>()[0]));
  CHECK(std::isnan(n.hardshrink(0.5).host<float>()[0]));
  CHECK(n.hardshrink(0.5).host<float>()[1] == 0.0f);
}

TEST_CASE("series parity: empty inner dimension and 0-d inputs", "[series][parity]") {
  const auto a = pluss::make_series(std::vector<float>{}, {3, 0});
  const auto b = pluss::make_series(std::vector<float>{}, {0, 4});
  const auto c = a.matmul(b);
  REQUIRE(c.numel() == 12);
  for (const float v : c.host<float>()) CHECK(v == 0.0f);
  const auto s = pluss::make_series(std::vector<float>{2.0f, 3.0f}, {2}).sum();
  CHECK(s.cummax(0).dim() == 0);
  CHECK(s.flip(0).dim() == 0);
  CHECK(s.transpose(0, -1).dim() == 0);
}
