// Regression tests for the Series correctness pass: results follow ATen's dtype and edge-value rules.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <pluss/pluss.h>

#include <cmath>
#include <numbers>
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
  CHECK_THAT(a[0], WithinAbs(std::numbers::pi, 1e-15));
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

TEST_CASE("series parity: Bessel functions of real order stay accurate at large and small arguments", "[series][parity][bessel]") {
  const auto x = pluss::make_series(std::vector<double>{50.0}, {1});
  CHECK_THAT(x.besselj(2.5).host<double>()[0], WithinAbs(0.023037219509625534, 1e-12));
  CHECK_THAT(x.bessely(2.5).host<double>()[0], WithinAbs(0.11053044455625438, 1e-12));
  const double pi = 3.14159265358979323846;
  const auto small = pluss::make_series(std::vector<double>{0.001}, {1});
  const double k_half = std::sqrt(pi / (2.0 * 0.001)) * std::exp(-0.001);  // K_{1/2}(x) has a closed form
  CHECK_THAT(small.besselk(0.5).host<double>()[0] / k_half, WithinAbs(1.0, 1e-12));
  const auto ten = pluss::make_series(std::vector<double>{10.0}, {1});
  const double i_half = std::sqrt(2.0 / (pi * 10.0)) * std::sinh(10.0);  // I_{1/2}(x) has a closed form
  CHECK_THAT(ten.besseli(0.5).host<double>()[0] / i_half, WithinAbs(1.0, 1e-12));
}

TEST_CASE("series parity: grouped variance is two-pass and NaN when the group is no larger than ddof", "[series][parity]") {
  const auto v = pluss::make_series(std::vector<double>{1e8 + 1.0, 1e8 + 3.0, 1e8 + 2.0, 5.0}, {4});
  const auto ids = pluss::make_series(std::vector<std::int64_t>{0, 0, 0, 1}, {4});
  const auto var1 = v.grouped_var(ids, 3, 1).host<double>();
  CHECK_THAT(var1[0], WithinAbs(1.0, 1e-9));  // large common offset does not cancel the variance
  CHECK(std::isnan(var1[1]));                  // one member, ddof 1
  CHECK(std::isnan(var1[2]));                  // empty group
  CHECK(std::isnan(v.grouped_var(ids, 3, 2).host<double>()[1]));
  CHECK_THAT(v.grouped_var(ids, 3, 0).host<double>()[1], WithinAbs(0.0, 1e-12));
}

TEST_CASE("series parity: selection and in-place edge cases", "[series][parity]") {
  auto tall = pluss::series::zeros({7, 3}, pluss::ScalarType::Float32);
  tall.fill_diagonal_(7.0, true);
  const auto t = tall.host<float>();
  CHECK(t[12] == 7.0f);   // row 4, column 0: the wrapped diagonal restarts after one skipped row
  CHECK(t[9] == 0.0f);    // row 3 is skipped
  const auto base = pluss::make_series(std::vector<float>{0, 0, 0, 0}, {4});
  const auto mask = pluss::make_series(std::vector<double>{1, 0, 1, 0}, {4}).to(pluss::ScalarType::Bool);
  const auto src = pluss::make_series(std::vector<float>{5, 6, 7, 8}, {4});
  const auto scattered = base.masked_scatter(mask, src).host<float>();  // a longer source is allowed
  CHECK(scattered == std::vector<float>{5, 0, 6, 0});
  const auto idx = pluss::make_series(std::vector<std::int64_t>{0, 0, 0}, {3});
  const auto vals = pluss::make_series(std::vector<std::int64_t>{-3, -4, -4}, {3});
  const auto z = pluss::make_series(std::vector<std::int64_t>{0}, {1});
  CHECK(z.scatter_reduce(0, idx, vals, "mean", true).host<std::int64_t>()[0] == -3);  // floor(-11 / 4)
  const auto zero_d = pluss::make_series(std::vector<float>{-2.0f}, {1}).sum();
  CHECK(zero_d.prelu(0.25).dim() == 0);
}

TEST_CASE("series parity: statistics and transforms of float32 return float32", "[series][parity]") {
  const auto x = pluss::make_series(std::vector<float>{1, 2, 4, 8, 16, 3}, {2, 3});
  CHECK(std::string(x.stat.kurtosis(1).dtype().name) == "float32");
  CHECK(std::string(x.stat.center(1).dtype().name) == "float32");
  CHECK(std::string(x.dct().dtype().name) == "float32");
  CHECK(std::string(x.nanvar(1).dtype().name) == "float32");
  CHECK(std::string(x.abs2().dtype().name) == "float32");
  auto y = x.clone(); y.abs2_();
  CHECK(y.host<float>()[0] == 1.0f);
}

TEST_CASE("series parity: in-place scatter_add_ broadcasts a source with size-1 dimensions", "[series][parity]") {
  auto m = pluss::make_series({{0.0, 0.0, 0.0, 0.0}, {0.0, 0.0, 0.0, 0.0}});
  const auto idx = pluss::make_series({{0LL, 1LL, 2LL, 3LL}, {0LL, 1LL, 2LL, 3LL}});
  const auto src = pluss::make_series({{1.0, 2.0, 3.0, 4.0}});
  m.scatter_add_(1, idx, src);
  CHECK(m.host<double>() == std::vector<double>{1, 2, 3, 4, 1, 2, 3, 4});
}

TEST_CASE("series parity: relu passes NaN through and zeroes negatives for float32 and float64", "[series][parity]") {
  const float nanf = std::numeric_limits<float>::quiet_NaN();
  const auto f = pluss::make_series(std::vector<float>{nanf, -1.0f, 2.0f, -std::numeric_limits<float>::infinity(), std::numeric_limits<float>::infinity()}, {5}).relu().host<float>();
  CHECK(std::isnan(f[0]));
  CHECK(f[1] == 0.0f);
  CHECK(f[2] == 2.0f);
  CHECK(f[3] == 0.0f);
  CHECK(std::isinf(f[4]));
  const auto d = pluss::make_series(std::vector<double>{std::numeric_limits<double>::quiet_NaN(), -1.0, 2.0}, {3}).relu().host<double>();
  CHECK(std::isnan(d[0]));
  CHECK(d[1] == 0.0);
  CHECK(d[2] == 2.0);
}

TEST_CASE("series parity: MPS follows the CPU dtype rules and accepts a longer masked_scatter_ source", "[series][parity][mps]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  const auto i = pluss::make_series(std::vector<std::int32_t>{1, 2, 3, 2}, {2, 2}).to(pluss::Platform::MPS);
  CHECK(std::string(i.sum().dtype().name) == "int64");
  CHECK(std::string(i.sum(1).dtype().name) == "int64");
  CHECK(std::string(i.prod(1).dtype().name) == "int64");
  CHECK(std::string(i.unique().dtype().name) == "int32");
  const auto f = pluss::make_series(std::vector<float>{1.0f, 2.0f, 2.0f, 5.0f}, {4}).to(pluss::Platform::MPS);
  CHECK(std::string(f.quantile(0.5).dtype().name) == "float32");
  CHECK(std::string(f.nanquantile(0.5).dtype().name) == "float32");
  CHECK(f.mode(0).platform() == pluss::Platform::MPS);
  CHECK(f.mode(0).to(pluss::Platform::CPU).item<float>() == 2.0f);
  auto t = pluss::make_series(std::vector<float>{0.0f, 0.0f, 0.0f}, {3}).to(pluss::Platform::MPS);
  const auto mask = pluss::make_series(std::vector<float>{1.0f, 0.0f, 1.0f}, {3}).to(pluss::Platform::MPS).gt(0.5);
  t.masked_scatter_(mask, f);
  CHECK(t.to(pluss::Platform::CPU).host<float>() == std::vector<float>{1.0f, 0.0f, 2.0f});
}

TEST_CASE("series parity: an empty Series has no maximum or minimum, and the softmax family still accepts it", "[series][parity]") {
  const auto e = pluss::series::empty({0}, pluss::ScalarType::Float32);
  CHECK_THROWS_AS(e.max(), pluss::Error);
  CHECK_THROWS_AS(e.min(), pluss::Error);
  CHECK_THROWS_AS(e.amax(), pluss::Error);
  CHECK_THROWS_AS(e.amin(0), pluss::Error);
  CHECK_THROWS_AS(e.norm(std::numeric_limits<double>::infinity()), pluss::Error);
  const auto m = pluss::series::empty({2, 0}, pluss::ScalarType::Float64);
  CHECK_THROWS_AS(m.max(1), pluss::Error);
  CHECK(m.amax(0).numel() == 0);  // the reduced dimension has elements; there are just no lanes
  CHECK(m.softmax(1).sizes() == m.sizes());
  CHECK(m.log_softmax(1).sizes() == m.sizes());
  const auto l = m.logsumexp(1).host<double>();
  CHECK(l == std::vector<double>(2, -std::numeric_limits<double>::infinity()));
  CHECK(std::isinf(e.logsumexp(0).item<float>()));
  CHECK(pluss::make_series(std::vector<float>{3.0f}, {}).max(0).item<float>() == 3.0f);
}

TEST_CASE("series parity: MPS integer pow, empty matmul and scatter_reduce without the input values", "[series][parity][mps]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  const auto mps = pluss::Platform::MPS;
  const auto cpu = pluss::Platform::CPU;
  const auto b = pluss::make_series(std::vector<std::int32_t>{2, 1, -1, 3}, {4}).to(mps);
  const auto e = pluss::make_series(std::vector<std::int32_t>{-1, -5, -3, 2}, {4}).to(mps);
  CHECK(b.pow(e).to(cpu).host<std::int32_t>() == std::vector<std::int32_t>{0, 1, -1, 9});
  const auto p = pluss::series::empty({2, 0}, pluss::ScalarType::Float32).to(mps)
                     .matmul(pluss::series::empty({0, 3}, pluss::ScalarType::Float32).to(mps));
  CHECK(p.to(cpu).host<float>() == std::vector<float>(6, 0.0f));
  const auto a = pluss::make_series(std::vector<float>{7.0f, 8.0f, 9.0f}, {3}).to(mps);
  const auto idx = pluss::make_series(std::vector<std::int64_t>{0, 0}, {2}).to(mps);
  const auto src = pluss::make_series(std::vector<float>{1.0f, 2.0f}, {2}).to(mps);
  CHECK(a.scatter_reduce(0, idx, src, "sum", false).to(cpu).host<float>() == std::vector<float>{3.0f, 8.0f, 9.0f});
  CHECK(a.scatter_reduce(0, idx, src, "amax", false).to(cpu).host<float>() == std::vector<float>{2.0f, 8.0f, 9.0f});
}

TEST_CASE("series parity: MPS keeps NaN, handles infinities and keeps dtypes in the elementwise functions", "[series][parity][mps]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  const auto mps = pluss::Platform::MPS;
  const auto cpu = pluss::Platform::CPU;
  const float nanf = std::numeric_limits<float>::quiet_NaN();
  const float inf = std::numeric_limits<float>::infinity();
  const auto x = pluss::make_series(std::vector<float>{nanf, -inf, inf, -8.0f}, {4}).to(mps);
  const auto read = [&](const pluss::Series& s) { return s.to(cpu).host<float>(); };
  CHECK(std::isnan(read(x.relu())[0]));
  CHECK(std::isnan(read(x.maximum(x))[0]));
  CHECK(std::isnan(read(x.clamp(-1.0, 1.0))[0]));
  CHECK(std::isnan(x.max().to(cpu).item<float>()));
  CHECK(read(x.tanh())[2] == 1.0f);
  CHECK(read(x.erf())[2] == 1.0f);
  CHECK(read(x.erfc())[1] == 2.0f);
  CHECK(read(x.lgamma())[2] == inf);
  CHECK(read(x.asinh())[1] == -inf);
  CHECK(read(x.cbrt())[3] == -2.0f);
  CHECK(std::isnan(read(x.floor_divide(2.0))[2]));
  const auto i = pluss::make_series(std::vector<std::int32_t>{3, 1, 2}, {3}).to(mps);
  CHECK(std::string(i.cumsum(0).dtype().name) == "int64");
  CHECK(std::string(i.cumprod(0).dtype().name) == "int64");
  CHECK(std::string(i.erf().dtype().name) == "float32");
  CHECK(i.median().to(cpu).item<std::int32_t>() == 2);
}

TEST_CASE("series parity: MPS integer elementwise, int64 scatter sums, mean and prod reductions, indexing", "[series][parity][mps]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  const auto mps = pluss::Platform::MPS;
  const auto cpu = pluss::Platform::CPU;
  const auto i = pluss::make_series(std::vector<std::int64_t>{0, 1, 4}, {3}).to(mps);
  CHECK(std::string(i.exp().dtype().name) == "float32");
  CHECK(i.reciprocal().to(cpu).host<float>()[1] == 1.0f);

  const std::int64_t big = 3000000000LL;  // the sum needs the carry between the two halves of an int64
  const auto base = pluss::make_series(std::vector<std::int64_t>{big, -5}, {2}).to(mps);
  const auto at = pluss::make_series(std::vector<std::int64_t>{0, 0, 1}, {3}).to(mps);
  const auto src = pluss::make_series(std::vector<std::int64_t>{big, 1, 3}, {3}).to(mps);
  CHECK(base.scatter_add(0, at, src).to(cpu).host<std::int64_t>() == std::vector<std::int64_t>{2 * big + 1, -2});
  // Metal has no 64-bit atomic maximum, so the device sorts the sources by destination and folds each run in one
  // thread (torch raises "not supported for torch.int64" here): the answer is the exact maximum, on the device
  const auto amax = base.scatter_reduce(0, at, src, "amax", true);
  CHECK(amax.platform() == mps);
  CHECK(amax.to(cpu).host<std::int64_t>() == std::vector<std::int64_t>{big, 3});

  const auto a = pluss::make_series(std::vector<std::int32_t>{10, -3}, {2}).to(mps);
  const auto s = pluss::make_series(std::vector<std::int32_t>{2, 5, -4}, {3}).to(mps);
  CHECK(a.scatter_reduce(0, at, s, "mean", true).to(cpu).host<std::int32_t>() == std::vector<std::int32_t>{5, -4});  // floor
  CHECK(a.scatter_reduce(0, at, s, "prod", true).to(cpu).host<std::int32_t>() == std::vector<std::int32_t>{100, 12});

  const auto m = pluss::make_series(std::vector<float>{1, 2, 3, 4, 5, 6}, {3, 2}).to(mps);
  const auto rows = pluss::make_series(std::vector<std::int64_t>{2, 0}, {2}).to(mps);
  CHECK(m.index({pluss::codem::ExtractSpec(rows)}).to(cpu).host<float>() == std::vector<float>{5, 6, 1, 2});
}

TEST_CASE("series parity: integer casts wrap, float64 logsumexp keeps its precision", "[series][parity]") {
  const auto big = pluss::make_series(std::vector<std::int64_t>{15032385529LL, 9007199254740993LL});
  REQUIRE(big.to(pluss::ScalarType::Int32).host<std::int32_t>() == std::vector<std::int32_t>{2147483641, 1});
  REQUIRE(big.to(pluss::ScalarType::Int64).host<std::int64_t>()[1] == 9007199254740993LL);

  // the reduced dimension is not the last one, so no vectorised path takes it
  const auto x = pluss::make_series(std::vector<double>{0.1, 0.2, 0.3, 0.4, 0.5, 0.6}, {2, 3});
  const auto r = x.logsumexp(0).host<double>();
  REQUIRE(std::abs(r[0] - std::log(std::exp(0.1) + std::exp(0.4))) < 1e-14);
}

TEST_CASE("series parity: Y Bessel functions of integer order are infinite at zero", "[series][parity]") {
  const auto zero = pluss::make_series(std::vector<double>{0.0});
  for (const double order : {0.0, 1.0, 2.0, -2.0}) {
    const double y = zero.bessely(order).host<double>()[0];
    REQUIRE(std::isinf(y));
    REQUIRE(y < 0.0);
  }
  REQUIRE(zero.bessely(-1.0).host<double>()[0] > 0.0);
}

TEST_CASE("series parity: MPS sorts stably on the device and never runs a missing kernel on the CPU", "[series][parity][mps]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  const auto mps = pluss::Platform::MPS;
  const auto cpu = pluss::Platform::CPU;
  const auto x = pluss::make_series(std::vector<float>{2, 1, 2, 1, 0, 2}, {2, 3}).to(mps);
  CHECK(x.argsort(1).to(cpu).host<std::int64_t>() == std::vector<std::int64_t>{1, 0, 2, 1, 0, 2});
  CHECK(x.argsort(1, true).to(cpu).host<std::int64_t>() == std::vector<std::int64_t>{0, 2, 1, 2, 0, 1});
  CHECK(x.cummax(1).to(cpu).host<float>() == std::vector<float>{2, 2, 2, 1, 1, 2});
  // torch dispatches i0 to MPS as well
  const auto bessel = x.i0();
  CHECK(bessel.platform() == mps);
  const auto got = bessel.to(cpu).host<float>();
  const std::vector<float> want{2.2795853f, 1.2660659f, 2.2795853f, 1.2660659f, 1.0f, 2.2795853f};
  for (std::size_t k = 0; k < want.size(); ++k) CHECK(got[k] == Catch::Approx(want[k]).epsilon(1e-5));
}

TEST_CASE("series parity: MPS finds unique values, counts and indexes without leaving the device", "[series][parity][gpu]") {
  if (!pluss::mps::is_ready()) {
    SUCCEED("MPS runtime unavailable on this host");
    return;
  }
  const auto x = pluss::make_series(std::vector<float>{3, 1, 3, 2, 1, 9}, {6}).to(pluss::pMPS);
  const auto places = pluss::make_series(std::vector<std::int64_t>{4, -1, 0}, {3}).to(pluss::pMPS);
  const auto values = [](const pluss::Series& s) {
    REQUIRE(s.platform() == pluss::pMPS);
    return s.to(pluss::pCPU).to(pluss::ScalarType::Float32).contiguous().host<float>().array().data;
  };
  using V = std::vector<float>;
  CHECK(values(x.unique(false)) == V{3, 1, 2, 9});  // first appearance
  CHECK(values(x.unique(true)) == V{1, 2, 3, 9});
  CHECK(values(x.gt(2.0).count()) == V{3});
  CHECK(values(x.gt(2.0).count(false)) == V{3});
  CHECK(values(x.index_select(0, places)) == V{1, 9, 3});
  const auto parts = pluss::series::complex(x, x);
  REQUIRE(parts.platform() == pluss::pMPS);
  CHECK(parts.scalar_type() == pluss::ScalarType::Complex64);
  // torch has no MPS frexp (it raises); here the two Metal kernels return mantissa in [0.5, 1) and the exponent
  const auto split = x.frexp();
  CHECK(split.first.platform() == pluss::pMPS);
  CHECK(split.second.platform() == pluss::pMPS);
  CHECK(values(split.first) == V{0.75f, 0.5f, 0.75f, 0.5f, 0.5f, 0.5625f});
  CHECK(values(split.second) == V{2, 1, 2, 2, 1, 4});
}
