#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <pluss/pluss.h>

#include <cmath>
#include <utility>
#include <functional>
#include <cstddef>
#include <string>
#include <complex>
#include <cstdint>
#include <vector>

namespace {

using cf = std::complex<float>;

void require_close_c_(const pluss::Series& mps, const pluss::Series& cpu, float tol, const char* label) {
  const auto got = mps.to(pluss::pCPU).flatten(0, -1).items<cf>();
  const auto want = cpu.flatten(0, -1).items<cf>();
  REQUIRE(got.size() == want.size());
  for (std::size_t i = 0; i < got.size(); ++i) {
    INFO(label << " i=" << i << " got=" << got[i] << " want=" << want[i]);
    REQUIRE(std::abs(got[i] - want[i]) <= tol * (1.0f + std::abs(want[i])));
  }
}

void require_close_f_(const pluss::Series& mps, const pluss::Series& cpu, float tol, const char* label) {
  const auto got = mps.to(pluss::pCPU).flatten(0, -1).items<float>();
  const auto want = cpu.flatten(0, -1).items<float>();
  REQUIRE(got.size() == want.size());
  for (std::size_t i = 0; i < got.size(); ++i) {
    INFO(label << " i=" << i << " got=" << got[i] << " want=" << want[i]);
    REQUIRE(std::fabs(got[i] - want[i]) <= tol * (1.0f + std::fabs(want[i])));
  }
}

template <class T>
void require_equal_(const pluss::Series& mps, const pluss::Series& cpu, const char* label) {
  const auto got = mps.to(pluss::pCPU).flatten(0, -1).items<T>();
  const auto want = cpu.flatten(0, -1).items<T>();
  REQUIRE(got.size() == want.size());
  for (std::size_t i = 0; i < got.size(); ++i) {
    INFO(label << " i=" << i);
    REQUIRE(got[i] == want[i]);
  }
}

void require_same_(const std::string& label, const pluss::Series& gpu, const pluss::Series& cpu) {
  const auto got = gpu.to(pluss::pCPU).to(pluss::ScalarType::Float64).flatten(0, -1).items<double>();
  const auto want = cpu.to(pluss::ScalarType::Float64).flatten(0, -1).items<double>();
  INFO(label);
  REQUIRE(gpu.scalar_type() == cpu.scalar_type());
  REQUIRE(got.size() == want.size());
  for (std::size_t i = 0; i < got.size(); ++i) REQUIRE(std::fabs(got[i] - want[i]) <= 1e-5 * (1 + std::fabs(want[i])));
}

} // namespace

TEST_CASE("MPS complex64 square, cumsum, cumprod and inverse hyperbolics match CPU", "[mps][complex]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  const auto z = pluss::make_series(
      std::vector<cf>{{0.5f, 0.25f}, {1.5f, -0.5f}, {0.3f, 0.8f}, {-0.7f, 0.2f}, {1.1f, 1.2f}, {0.9f, -0.4f}},
      {2, 3});
  const auto m = z.to(pluss::pMPS);
  require_close_c_(m.square(), z.square(), 1e-5f, "square");
  require_close_c_(m.cumsum(1), z.cumsum(1), 1e-5f, "cumsum");
  require_close_c_(m.cumprod(1), z.cumprod(1), 1e-4f, "cumprod");
  require_close_c_(m.rsqrt(), z.rsqrt(), 1e-4f, "rsqrt");
  require_close_c_(m.asinh(), z.asinh(), 1e-4f, "asinh");
  require_close_c_(m.add(1.5).acosh(), z.add(1.5).acosh(), 1e-4f, "acosh");
  require_close_c_(m.mul(0.3).atanh(), z.mul(0.3).atanh(), 1e-4f, "atanh");
  REQUIRE(m.isnan().to(pluss::pCPU).flatten(0, -1).items<bool>() == z.isnan().flatten(0, -1).items<bool>());
  REQUIRE(m.isinf().to(pluss::pCPU).flatten(0, -1).items<bool>() == z.isinf().flatten(0, -1).items<bool>());
}

TEST_CASE("MPS float32 lgamma matches CPU including reflection and poles", "[mps][float32]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  const auto x = pluss::make_series(std::vector<float>{0.1f, 0.5f, 1.0f, 2.5f, 7.3f, 20.0f, -0.5f, -1.5f, -2.3f}, {9});
  require_close_f_(x.to(pluss::pMPS).lgamma(), x.lgamma(), 2e-4f, "lgamma");
}

TEST_CASE("MPS integer dtypes match CPU for rounding, comparison, scan and join ops", "[mps][integer]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  const auto a = pluss::make_series(std::vector<std::int64_t>{-3, 4, 0, 7, -1, 2}, {2, 3});
  const auto b = pluss::make_series(std::vector<std::int64_t>{2, -5, 1, 7, 3, -2}, {2, 3});
  const auto am = a.to(pluss::pMPS);
  const auto bm = b.to(pluss::pMPS);
  require_equal_<std::int64_t>(am.square(), a.square(), "square");
  require_equal_<std::int64_t>(am.relu(), a.relu(), "relu");
  require_equal_<std::int64_t>(am.floor(), a.floor(), "floor");
  require_equal_<std::int64_t>(am.ceil(), a.ceil(), "ceil");
  require_equal_<std::int64_t>(am.maximum(bm), a.maximum(b), "maximum");
  require_equal_<std::int64_t>(am.minimum(bm), a.minimum(b), "minimum");
  require_equal_<std::int64_t>(am.clamp_min(0.0), a.clamp_min(0.0), "clamp_min");
  require_equal_<std::int64_t>(am.cumsum(1), a.cumsum(1), "cumsum");
  require_equal_<std::int64_t>(am.unite({bm}, 1), a.unite({b}, 1), "unite");
  require_equal_<std::int64_t>(am.abs().pow(bm.abs()), a.abs().pow(b.abs()), "pow");
  require_equal_<bool>(am.isnan(), a.isnan(), "isnan");
  require_close_f_(am.div(bm.add(10)), a.div(b.add(10)), 1e-6f, "true division");
}

TEST_CASE("MPS float32 unique, median, nextafter, cov and corrcoef match CPU on the device", "[mps][float32]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  const auto x = pluss::make_series(std::vector<float>{3, 1, 2, 9, 5, 4, 3, 1}, {2, 4});
  const auto m = x.to(pluss::pMPS);
  require_close_f_(m.unique(), x.unique(), 0.0f, "unique");
  require_close_f_(m.median(), x.median(), 0.0f, "median");
  require_close_f_(m.median(1), x.median(1), 0.0f, "median(dim)");

  const float nan = std::nanf("");
  const auto with_nan = pluss::make_series(std::vector<float>{3, nan, 2, 9, 5, 4, 3, 1}, {2, 4});
  const auto with_nan_mps = with_nan.to(pluss::pMPS);
  require_close_f_(with_nan_mps.nanmedian(), with_nan.nanmedian(), 0.0f, "nanmedian");
  require_close_f_(with_nan_mps.nanmedian(1), with_nan.nanmedian(1), 0.0f, "nanmedian(dim)");
  REQUIRE(std::isnan(with_nan_mps.median().to(pluss::pCPU).item<float>()));

  const auto mixed = pluss::make_series(std::vector<float>{3, -1, 2, -1, nan, 3, nan, 0.5f}, {8});
  const auto unique_cpu = mixed.unique().flatten(0, -1).items<float>();
  const auto unique_mps = mixed.to(pluss::pMPS).unique().to(pluss::pCPU).flatten(0, -1).items<float>();
  REQUIRE(unique_mps.size() == unique_cpu.size());
  REQUIRE(unique_mps.size() == 5);

  const auto from = pluss::make_series(std::vector<float>{0, 1, -1, 2.5f, -3}, {5});
  const auto toward = pluss::make_series(std::vector<float>{1, 0, 0, 2.5f, 10}, {5});
  require_close_f_(from.to(pluss::pMPS).nextafter(toward.to(pluss::pMPS)), from.nextafter(toward), 0.0f, "nextafter");

  const auto data = pluss::make_series(std::vector<float>{1, 2, 3, 4, 5, 6, 7, 8, 2, 1, 0, 4}, {3, 4});
  require_close_f_(data.to(pluss::pMPS).cov(), data.cov(), 1e-5f, "cov");
  require_close_f_(data.to(pluss::pMPS).corrcoef(), data.corrcoef(), 1e-5f, "corrcoef");
}

TEST_CASE("MPS int64 arithmetic, reductions and sorting are exact beyond 2^24 and 2^31", "[mps][integer][exact]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  const auto a = pluss::make_series(
      std::vector<std::int64_t>{5000000001LL, -7000000003LL, 2LL, 9000000007LL, 5500000005LL, -4LL}, {6});
  const auto b = pluss::make_series(
      std::vector<std::int64_t>{5LL, 15000000023LL, -8LL, 2500000029LL, 7LL, 9500000031LL}, {6});
  const auto am = a.to(pluss::pMPS);
  const auto bm = b.to(pluss::pMPS);
  require_equal_<std::int64_t>(am.add(bm), a.add(b), "add");
  require_equal_<std::int64_t>(am.sub(bm), a.sub(b), "sub");
  require_equal_<std::int64_t>(am.mul(bm), a.mul(b), "mul");
  require_equal_<std::int64_t>(am.neg(), a.neg(), "neg");
  require_equal_<std::int64_t>(am.abs(), a.abs(), "abs");
  require_equal_<std::int64_t>(am.maximum(bm), a.maximum(b), "maximum");
  // A GPU that cannot order int64 exactly (some virtual ones) raises; it never returns a rounded order.
  try {
    const auto sorted = am.sort();
    const auto order = am.argsort();
    require_equal_<std::int64_t>(sorted, a.sort(), "sort");
    require_equal_<std::int64_t>(order, a.argsort(), "argsort");
  } catch (const pluss::Error& e) {
    WARN("int64 sort unavailable on this GPU: " << e.message());
  }
  require_equal_<std::int64_t>(am.sum(), a.sum(), "sum");
  require_equal_<std::int64_t>(am.max(), a.max(), "max");
  require_equal_<std::int64_t>(am.min(), a.min(), "min");
  require_equal_<std::int64_t>(am.cumsum(0), a.cumsum(0), "cumsum");
  require_equal_<bool>(am.gt(bm), a.gt(b), "gt");
  require_equal_<std::int64_t>(am.floor_divide(bm.abs().add(1)), a.floor_divide(b.abs().add(1)), "floor_divide");
  require_equal_<std::int64_t>(am.remainder(bm.abs().add(1)), a.remainder(b.abs().add(1)), "remainder");
  require_equal_<std::int64_t>(am.fmod(bm.abs().add(1)), a.fmod(b.abs().add(1)), "fmod");
  // 16777217 is the first int32 that float32 cannot hold.
  const auto small = pluss::make_series(std::vector<std::int32_t>{16777217, 16777219}, {2});
  require_equal_<std::int32_t>(small.to(pluss::pMPS).add(small.to(pluss::pMPS)), small.add(small), "int32 add past 2^24");
}

TEST_CASE("MPS ops on a slice of a tensor the device just wrote read the device data", "[mps][view]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  const auto a = pluss::make_series(std::vector<float>{1, 2, 3, 4, 5, 6}, {6}).to(pluss::pMPS);
  const auto b = pluss::make_series(std::vector<float>{10, 20, 30, 40, 50, 60}, {6}).to(pluss::pMPS);
  const auto written = a.add(b);                       // device-written, never read back
  const auto doubled = written.slice(0, 2, 5).mul(2.0); // a view with a storage offset
  require_close_f_(doubled, pluss::make_series(std::vector<float>{66, 88, 110}, {3}), 0.0f, "slice of device-written");
}

TEST_CASE("MPS integer matmul, large-exponent pow, fractional clamp and division by zero", "[mps][integer][exact]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  // int64 matmul with products far beyond float32's exact range.
  const auto a = pluss::make_series(std::vector<std::int64_t>{5000000001LL, 3, -7, 100000000003LL, 2, 9}, {2, 3});
  const auto b = pluss::make_series(std::vector<std::int64_t>{4, 5000000007LL, 6, -8, 1000003, 2}, {3, 2});
  require_equal_<std::int64_t>(a.to(pluss::pMPS).matmul(b.to(pluss::pMPS)), a.matmul(b), "int64 matmul");

  // The exponent bits are read with integer arithmetic, so an exponent past 2^24 is exact.
  const auto base = pluss::make_series(std::vector<std::int64_t>{1, -1, 2}, {3});
  const auto exponent = pluss::make_series(std::vector<std::int64_t>{16777217, 16777217, 40}, {3});
  require_equal_<std::int64_t>(base.to(pluss::pMPS).pow(exponent.to(pluss::pMPS)), base.pow(exponent), "pow exponent >= 2^24");

  // An integer tensor takes a fractional bound truncated toward zero, as on the CPU.
  const auto ints = pluss::make_series(std::vector<std::int64_t>{-3, 0, 1, 2, 5}, {5});
  const auto ints_mps = ints.to(pluss::pMPS);
  require_equal_<std::int64_t>(ints_mps.clamp_min(0.5), ints.clamp_min(0.5), "clamp_min 0.5");
  require_equal_<std::int64_t>(ints_mps.clamp_max(1.5), ints.clamp_max(1.5), "clamp_max 1.5");
  require_equal_<std::int64_t>(ints_mps.clamp(0.5, 2.5), ints.clamp(0.5, 2.5), "clamp(0.5, 2.5)");

  // Integer division by zero follows IEEE: floor(x / 0) = +-inf, 0 // 0 and any x % 0 are NaN. Integers cannot hold those,
  // so a division with a zero divisor comes back in floating point; one without a zero stays integer.
  const auto numerator = pluss::make_series(std::vector<std::int64_t>{7, -7, 0, 5}, {4});
  const auto divisor = pluss::make_series(std::vector<std::int64_t>{0, 0, 0, 3}, {4});
  const auto as_doubles = [](const pluss::Series& x) {
    return x.to(pluss::pCPU).to(pluss::ScalarType::Float64).flatten(0, -1).items<double>();
  };
  for (const auto platform : {pluss::pCPU, pluss::pMPS}) {
    const auto n = numerator.to(platform);
    const auto d = divisor.to(platform);
    const auto q = as_doubles(n.floor_divide(d));
    REQUIRE((std::isinf(q[0]) && q[0] > 0));
    REQUIRE((std::isinf(q[1]) && q[1] < 0));
    REQUIRE(std::isnan(q[2]));
    REQUIRE(q[3] == 1.0);
    const auto r = as_doubles(n.remainder(d));
    REQUIRE((std::isnan(r[0]) && std::isnan(r[1]) && std::isnan(r[2])));
    REQUIRE(r[3] == 2.0);
    const auto f = as_doubles(n.fmod(d));
    REQUIRE((std::isnan(f[0]) && std::isnan(f[1]) && std::isnan(f[2])));
    REQUIRE(f[3] == 2.0);
  }
  // An integer or a boolean is always finite: isfinite answers "yes" everywhere (it used to raise), and nothing is NaN or infinite.
  const auto whole = pluss::make_series(std::vector<std::int64_t>{1, -2, 3}, {3});
  for (const auto platform : {pluss::pCPU, pluss::pMPS}) {
    const auto w = whole.to(platform);
    REQUIRE(w.isfinite().to(pluss::pCPU).host<bool>() == std::vector<bool>({true, true, true}));
    REQUIRE(w.isnan().to(pluss::pCPU).host<bool>() == std::vector<bool>({false, false, false}));
    REQUIRE(w.isinf().to(pluss::pCPU).host<bool>() == std::vector<bool>({false, false, false}));
  }
  // With no zero divisor the result stays integer.
  REQUIRE(numerator.floor_divide(pluss::make_series(std::vector<std::int64_t>{2, 2, 2, 2}, {4})).scalar_type() ==
          pluss::ScalarType::Int64);
}

TEST_CASE("MPS factories match CPU", "[mps][factory]") {
  using T = pluss::ScalarType;
  const auto M = pluss::Platform::MPS, C = pluss::Platform::CPU;
  for (T t : {T::Float32, T::Float16, T::BFloat16, T::Int64, T::Int32, T::Int16, T::Int8, T::UInt8, T::Bool}) {
    const std::string d = " dtype " + std::to_string(static_cast<int>(t));
    require_same_("zeros" + d, pluss::series::zeros({3, 5}, t, M), pluss::series::zeros({3, 5}, t, C));
    require_same_("ones" + d, pluss::series::ones({3, 5}, t, M), pluss::series::ones({3, 5}, t, C));
    require_same_("full" + d, pluss::series::full({7}, 3.0, t, M), pluss::series::full({7}, 3.0, t, C));
    require_same_("arange" + d, pluss::series::arange(0, 9, 1, t, M), pluss::series::arange(0, 9, 1, t, C));
    require_same_("arange by halves" + d, pluss::series::arange(0, 5, 0.5, t, M), pluss::series::arange(0, 5, 0.5, t, C));
    require_same_("eye" + d, pluss::series::eye(3, 5, t, M), pluss::series::eye(3, 5, t, C));
    require_same_("eye tall" + d, pluss::series::eye(6, 2, t, M), pluss::series::eye(6, 2, t, C));
  }
  require_same_("complex zeros", pluss::series::zeros({4}, T::Complex64, M).real(),
                pluss::series::zeros({4}, T::Complex64, C).real());
  require_same_("linspace", pluss::series::linspace(-1.0, 1.0, 11, T::Float32, M),
                pluss::series::linspace(-1.0, 1.0, 11, T::Float32, C));

  // The random factories draw on the GPU: a seed gives the same values again, spread as asked.
  const auto u = pluss::series::rand({4000}, T::Float32, 7, M);
  require_same_("rand again", u, pluss::series::rand({4000}, T::Float32, 7, M).to(pluss::pCPU));
  REQUIRE(u.min().item<float>() >= 0.0f);
  REQUIRE(u.max().item<float>() < 1.0f);
  REQUIRE(std::fabs(u.mean().item<float>() - 0.5f) < 0.03f);
  const auto n = pluss::series::randn({4000}, T::Float32, 7, M);
  REQUIRE(std::fabs(n.mean().item<float>()) < 0.08f);
  REQUIRE(std::fabs(n.std().item<float>() - 1.0f) < 0.05f);
}

TEST_CASE("MPS Cholesky and LU solvers match CPU, singly, batched and with gradients", "[mps][linearalg]") {
  namespace la = pluss::subsp::linearalg;
  if (!pluss::mps::is_ready()) return;
  using pluss::Series;
  const auto close = [](const std::string& label, const Series& gpu, const Series& cpu, double tol = 2e-4) {
    INFO(label);
    REQUIRE(gpu.platform() == pluss::pMPS);
    REQUIRE(std::vector<std::int64_t>(gpu.sizes().begin(), gpu.sizes().end()) ==
            std::vector<std::int64_t>(cpu.sizes().begin(), cpu.sizes().end()));
    const auto got = gpu.to(pluss::pCPU).to(pluss::ScalarType::Float64).flatten(0, -1).items<double>();
    const auto want = cpu.to(pluss::ScalarType::Float64).flatten(0, -1).items<double>();
    for (std::size_t i = 0; i < got.size(); ++i) {
      INFO(i << ": " << got[i] << " against " << want[i]);
      if (std::isnan(want[i])) REQUIRE(std::isnan(got[i]));
      else REQUIRE(std::fabs(got[i] - want[i]) <= tol * (1 + std::fabs(want[i])));
    }
  };
  // Three matrices: positive definite, one that needs row exchanges, and one with a negative determinant.
  const std::vector<std::vector<float>> mats{
      {4, 1, .5f, 1, 3, .7f, .5f, .7f, 2.5f}, {0, 2, 1, 3, 0, 1, 1, 1, 4}, {1, 2, 3, 2, 1, 1, 3, 1, 5}};
  std::vector<float> all;
  for (const auto& m : mats) all.insert(all.end(), m.begin(), m.end());
  const Series spd = pluss::make_series(mats[0], {3, 3});
  const Series b = pluss::make_series(std::vector<float>{1, -.2f, .4f, 1.5f, -1.1f, .8f}, {3, 2});
  const Series v = pluss::make_series(std::vector<float>{1, -2, .5f}, {3});
  const auto M = [](const Series& s) { return s.to(pluss::ScalarType::Float32).to(pluss::pMPS); };

  for (std::size_t k = 0; k < mats.size(); ++k) {
    const std::string name = " matrix " + std::to_string(k);
    const Series a = pluss::make_series(mats[k], {3, 3});
    close("inverse" + name, la::inverse(M(a)), la::inverse(a));
    close("lu_solve matrix" + name, la::lu_solve(M(a), M(b)), la::lu_solve(a, b));
    close("lu_solve vector" + name, la::lu_solve(M(a), M(v)), la::lu_solve(a, v));
    close("det" + name, la::det(M(a)), la::det(a));
    close("logdet" + name, la::logdet(M(a)), la::logdet(a));
    close("slogdet" + name, la::slogdet(M(a)), la::slogdet(a));
  }
  for (bool upper : {false, true}) {
    const Series f = la::cholesky(spd, upper);
    close("cholesky", la::cholesky(M(spd), upper), f);
    close("cholesky_solve matrix", la::cholesky_solve(M(f), M(b), upper), la::cholesky_solve(f, b, upper));
    close("cholesky_solve vector", la::cholesky_solve(M(f), M(v.reshape({3, 1})), upper),
          la::cholesky_solve(f, v.reshape({3, 1}), upper));
    close("cholesky_inverse", la::cholesky_inverse(M(f), upper), la::cholesky_inverse(f, upper));
  }

  const Series batch = pluss::make_series(all, {3, 3, 3});
  close("batched inverse", la::inverse(M(batch)), la::inverse(batch));
  close("batched det", la::det(M(batch)), la::det(batch));
  close("batched slogdet", la::slogdet(M(batch)), la::slogdet(batch));
  const Series rhs3 = b.reshape({1, 3, 2}).expand({3, 3, 2}, true).contiguous();
  close("batched lu_solve", la::lu_solve(M(batch), M(rhs3)), la::lu_solve(batch, rhs3));
  const Series spds = spd.reshape({1, 3, 3}).expand({2, 3, 3}, true).contiguous();
  close("batched cholesky", la::cholesky(M(spds), false), la::cholesky(spds, false));

  for (bool upper : {false, true}) {
    for (bool unit : {false, true}) {
      close("triangular_solve matrix", la::triangular_solve(M(spd), M(b), upper, unit), la::triangular_solve(spd, b, upper, unit));
      close("triangular_solve vector", la::triangular_solve(M(spd), M(v), upper, unit), la::triangular_solve(spd, v, upper, unit));
    }
  }

  // What has no answer raises.
  const Series indefinite = M(pluss::make_series(std::vector<float>{1, 2, 2, 1}, {2, 2}));
  const Series singular = M(pluss::make_series(std::vector<float>{1, 2, 2, 4}, {2, 2}));
  const Series two = M(pluss::make_series(std::vector<float>{1, 1}, {2}));
  CHECK_THROWS_AS(la::cholesky(indefinite, false), pluss::Error);
  CHECK_THROWS_AS(la::inverse(singular), pluss::Error);
  CHECK_THROWS_AS(la::lu_solve(singular, two), pluss::Error);
  close("det of a singular matrix", la::det(singular), pluss::series::zeros({}, pluss::ScalarType::Float32));

  // Gradients of the sum of each result, against the CPU's.
  const auto slope = [](const std::function<Series(const Series&)>& f, const Series& value) {
    Series x = value.detach().clone();  // a leaf of its own on each platform
    x.tracks_slope_(true);
    f(x).sum().reverse();
    return x.sensitivity();
  };
  const std::vector<std::pair<std::string, std::function<Series(const Series&)>>> ops{
      {"inverse", [](const Series& a) { return la::inverse(a); }},
      {"cholesky", [](const Series& a) { return la::cholesky(a, false); }},
      {"cholesky_inverse", [](const Series& a) { return la::cholesky_inverse(la::cholesky(a, false), false); }},
      {"lu_solve", [](const Series& a) { return la::lu_solve(a, a.sum(1).reshape({3, 1})); }},
      {"logdet", [](const Series& a) { return la::logdet(a); }},
      {"det", [](const Series& a) { return la::det(a); }},
  };
  for (const auto& [name, op] : ops) close(name + " gradient", slope(op, M(spd)), slope(op, spd), 2e-3);
}

TEST_CASE("MPS diagonal and trace of a higher-rank Series match CPU, and bad arguments raise clearly", "[mps][diagonal]") {
  if (!pluss::mps::is_ready()) return;
  const pluss::Series cpu = pluss::series::arange(0, 60, 1, pluss::ScalarType::Float32, pluss::pCPU).reshape({3, 4, 5});
  const pluss::Series gpu = cpu.to(pluss::pMPS);
  require_same_("diagonal 0,1", gpu.diagonal(0, 0, 1), cpu.diagonal(0, 0, 1));
  require_same_("diagonal offset", gpu.diagonal(1, 1, 2), cpu.diagonal(1, 1, 2));
  require_same_("diagonal negative offset", gpu.diagonal(-1, 0, 2), cpu.diagonal(-1, 0, 2));
  require_same_("trace", gpu.trace(), cpu.trace());
  const pluss::Series one = pluss::series::arange(0, 1, 1, pluss::ScalarType::Float32, pluss::pMPS);
  REQUIRE_THROWS_WITH(one.mean(1, false), Catch::Matchers::ContainsSubstring("dim out of range"));
  REQUIRE_THROWS_WITH(one.argmax(1, false), Catch::Matchers::ContainsSubstring("dim out of range"));
  REQUIRE_THROWS_WITH(one.argmin(1, false), Catch::Matchers::ContainsSubstring("dim out of range"));
}

TEST_CASE("MPS sort, argsort, topk and kthvalue match CPU for every dtype, length and direction", "[mps][sort]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  using pluss::Series;
  using pluss::ScalarType;
  const auto same = [](const std::string& label, const Series& gpu, const Series& cpu) {
    INFO(label);
    REQUIRE(gpu.platform() == pluss::pMPS);
    REQUIRE(gpu.scalar_type() == cpu.scalar_type());
    const auto got = gpu.to(pluss::pCPU).to(ScalarType::Float64).flatten(0, -1).items<double>();
    const auto want = cpu.to(ScalarType::Float64).flatten(0, -1).items<double>();
    REQUIRE(got.size() == want.size());
    for (std::size_t i = 0; i < got.size(); ++i) {
      INFO("i=" << i << " got " << got[i] << " want " << want[i]);
      REQUIRE(((std::isnan(got[i]) && std::isnan(want[i])) || got[i] == want[i]));
    }
  };
  const std::vector<ScalarType> dtypes{ScalarType::Float32, ScalarType::Float16, ScalarType::Int64, ScalarType::Int32,
                                       ScalarType::Int16,   ScalarType::Int8,    ScalarType::UInt8, ScalarType::Bool};
  for (const std::int64_t length : {1, 2, 5, 33, 129, 1000, 1025, 5000}) {
    for (const ScalarType dt : dtypes) {
      Series base = pluss::series::rand({3, length}, ScalarType::Float32, 7 + length, pluss::pCPU).mul(7.0).floor();  // many ties
      if (dt == ScalarType::Float32) {
        const Series hole = pluss::series::rand({3, length}, ScalarType::Float32, 99 + length, pluss::pCPU).lt(0.9);
        base = base.where(hole, pluss::series::full({3, length}, std::nan(""), ScalarType::Float32, pluss::pCPU));
      }
      if (dt == ScalarType::Int64) base = base.mul(3.0e11).sub(1.0e12);  // beyond what 32 bits or a float keeps exactly
      if (dt == ScalarType::Bool) base = base.gt(3.0);
      INFO("length " << length << " dtype " << static_cast<int>(dt));
      const Series cpu = base.to(dt);
      const Series gpu = cpu.to(pluss::pMPS);
      // The CPU reference sorts in a wider type of the same kind, then casts the values back.
      const bool is_float = dt == ScalarType::Float32 || dt == ScalarType::Float16;
      const Series ref = cpu.to(is_float ? ScalarType::Float32 : ScalarType::Int64);
      for (const bool descending : {false, true}) {
        const std::string label = "length " + std::to_string(length) + " dtype " + std::to_string(static_cast<int>(dt)) +
                                  (descending ? " descending" : " ascending");
        INFO(label);
        same("sort " + label, gpu.sort(1, descending, true), ref.sort(1, descending, true).to(dt));
        same("argsort " + label, gpu.argsort(1, descending, true), ref.argsort(1, descending, true));
      }
      if (length >= 3) {
        same("topk", gpu.topk(3, 1, true, true), ref.topk(3, 1, true, true).to(dt));
        same("kthvalue", gpu.kthvalue(2, 1, false), ref.kthvalue(2, 1, false).to(dt));
      }
    }
  }
  const Series cpu = pluss::series::rand({6, 5, 4}, ScalarType::Float32, 3, pluss::pCPU);
  const Series gpu = cpu.to(pluss::pMPS);
  for (const std::int64_t d : {0, 1, 2}) {
    same("sort dim", gpu.sort(d, false, true), cpu.sort(d, false, true));
    same("argsort dim", gpu.argsort(d, true, true), cpu.argsort(d, true, true));
  }
  const Series empty = pluss::series::zeros({0, 4}, ScalarType::Float32, pluss::pMPS);
  REQUIRE(empty.sort(1, false, true).sizes()[0] == 0);
}

TEST_CASE("MPS sort keeps -0.0 and 0.0 in their original order, and kthvalue of an empty Series is empty", "[mps][sort]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  const auto x = pluss::make_series(std::vector<float>{0.0f, -0.0f, 0.0f, -0.0f, 1.0f, -1.0f}, {6});
  const auto got = x.to(pluss::pMPS).argsort(0, false, true).to(pluss::pCPU).items<std::int64_t>();
  const auto want = x.argsort(0, false, true).items<std::int64_t>();
  REQUIRE(got == want);
  const auto empty = pluss::series::zeros({0, 4}, pluss::ScalarType::Float32, pluss::pMPS);
  const auto kth = empty.kthvalue(1, -1, false);
  REQUIRE(kth.platform() == pluss::pMPS);
  REQUIRE(kth.numel() == 0);
}

TEST_CASE("MPS special functions match the CPU in float32", "[mps][special]") {
  if (!pluss::mps::is_ready()) { SUCCEED("MPS runtime unavailable"); return; }
  using pluss::Series;
  const auto close = [](const std::string& label, const Series& gpu, const Series& cpu, double rel) {
    INFO(label);
    REQUIRE(gpu.platform() == pluss::pMPS);
    const auto got = gpu.to(pluss::pCPU).to(pluss::ScalarType::Float64).flatten(0, -1).items<double>();
    const auto want = cpu.to(pluss::ScalarType::Float64).flatten(0, -1).items<double>();
    REQUIRE(got.size() == want.size());
    for (std::size_t i = 0; i < got.size(); ++i) {
      INFO("i=" << i << " got " << got[i] << " want " << want[i]);
      if (std::isnan(want[i])) { REQUIRE(std::isnan(got[i])); continue; }
      if (std::isinf(want[i])) { REQUIRE(got[i] == want[i]); continue; }
      REQUIRE(std::fabs(got[i] - want[i]) <= rel * (1.0 + std::fabs(want[i])));
    }
  };
  const Series pos = pluss::make_series(std::vector<float>{0.1f, 0.5f, 1.0f, 2.5f, 7.0f, 20.0f}, {6});
  const Series unit = pluss::make_series(std::vector<float>{-0.99f, -0.5f, 0.0f, 0.3f, 0.9f, 0.999f}, {6});
  const Series wide = pluss::make_series(std::vector<float>{-3.5f, -0.5f, 0.0f, 0.5f, 3.0f, 12.0f}, {6});
  close("digamma", pos.to(pluss::pMPS).digamma(), pos.digamma(), 1e-5);
  close("digamma negative", wide.to(pluss::pMPS).add(0.25).digamma(), wide.add(0.25).digamma(), 1e-4);
  close("erfinv", unit.to(pluss::pMPS).erfinv(), unit.erfinv(), 1e-5);
  close("i0", wide.to(pluss::pMPS).i0(), wide.i0(), 1e-5);
  close("sinc", wide.to(pluss::pMPS).sinc(), wide.sinc(), 1e-4);
  close("polygamma", pos.to(pluss::pMPS).polygamma(2), pos.polygamma(2), 1e-4);
  close("igamma", pos.to(pluss::pMPS).igamma(pos.to(pluss::pMPS).flip(0)), pos.igamma(pos.flip(0)), 1e-4);
  close("igammac", pos.to(pluss::pMPS).igammac(pos.to(pluss::pMPS).flip(0)), pos.igammac(pos.flip(0)), 1e-4);
  close("mvlgamma", pos.add(2.0).to(pluss::pMPS).mvlgamma(3), pos.add(2.0).mvlgamma(3), 1e-4);
  const auto fr = wide.to(pluss::pMPS).frexp();
  const auto fc = wide.frexp();
  close("frexp mantissa", fr.first, fc.first, 1e-6);
  REQUIRE(fr.second.to(pluss::pCPU).items<std::int32_t>() == fc.second.items<std::int32_t>());
  const auto b1 = pluss::make_series(std::vector<bool>{true, false, true}, {3});
  const auto b2 = pluss::make_series(std::vector<bool>{false, false, true}, {3});
  REQUIRE(b1.to(pluss::pMPS).maximum(b2.to(pluss::pMPS)).to(pluss::pCPU).items<bool>() == b1.maximum(b2).items<bool>());
  REQUIRE(b1.to(pluss::pMPS).minimum(b2.to(pluss::pMPS)).to(pluss::pCPU).items<bool>() == b1.minimum(b2).items<bool>());
}

TEST_CASE("MPS QR, SVD and eigh run on Metal and agree with the CPU", "[linalg][mps][decomposition]") {
  using pluss::Series;
  namespace la = pluss::subsp::linearalg;
  if (!pluss::mps::is_ready()) {
    SUCCEED("MPS runtime unavailable on this host");
    return;
  }
  auto err = [](const Series& a, const Series& b) {
    return a.to(pluss::pCPU).sub(b.to(pluss::pCPU)).abs().amax().item<float>();
  };
  const std::vector<std::pair<int, int>> shapes{{1, 1}, {5, 5}, {4, 3}, {3, 4}, {40, 17}, {17, 40}, {64, 64}, {200, 30}};
  for (const auto& [m, n] : shapes) {
    INFO("shape " << m << "x" << n);
    std::vector<float> data(static_cast<std::size_t>(m) * n);
    for (std::size_t i = 0; i < data.size(); ++i) data[i] = std::sin(0.37f * static_cast<float>(i) + 0.5f) + 0.1f * static_cast<float>(i % 7);
    const Series cpu = pluss::make_series(data, {m, n});
    const Series gpu = cpu.to(pluss::pMPS);
    const float scale = 1.0f + cpu.abs().amax().item<float>();
    // QR: the CPU's signs and values.
    for (bool reduced : {true, false}) {
      const Series q = la::qr_q(gpu, reduced), r = la::qr_r(gpu, reduced);
      REQUIRE(q.platform() == pluss::pMPS);
      REQUIRE(err(q.matmul(r), gpu) < 2e-4f * scale * static_cast<float>(m));
      REQUIRE(err(la::qr_r(cpu, reduced), r) < 2e-4f * scale * static_cast<float>(m));
    }
    // SVD: singular values and reconstruction, with orthonormal factors, reduced and full.
    for (bool full : {false, true}) {
      const auto s = la::svd(gpu, full);
      const auto c = la::svd(cpu, full);
      REQUIRE(s.u.platform() == pluss::pMPS);
      REQUIRE(err(s.s, c.s) < 3e-4f * scale * static_cast<float>(std::max(m, n)));
      const std::int64_t k = std::min(m, n);
      const Series us = s.u.slice(1, 0, k).mul(s.s.unsqueeze(0));
      REQUIRE(err(us.matmul(s.vh.slice(0, 0, k)), gpu) < 3e-4f * scale * static_cast<float>(std::max(m, n)));
      const Series ident_u = s.u.transpose(0, 1).matmul(s.u);
      REQUIRE(err(ident_u, pluss::series::eye(ident_u.sizes()[0], ident_u.sizes()[0], pluss::ScalarType::Float32)) < 3e-4f);
      const Series ident_v = s.vh.matmul(s.vh.transpose(0, 1));
      REQUIRE(err(ident_v, pluss::series::eye(ident_v.sizes()[0], ident_v.sizes()[0], pluss::ScalarType::Float32)) < 3e-4f);
    }
  }
  for (int n : {1, 2, 7, 33, 100}) {
    INFO("eigh " << n);
    std::vector<float> data(static_cast<std::size_t>(n) * n);
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < n; ++j) data[static_cast<std::size_t>(i) * n + j] = std::cos(0.3f * static_cast<float>(i + j)) + (i == j ? 2.0f : 0.0f) + 0.01f * static_cast<float>(i * j % 5);
    const Series cpu = pluss::make_series(data, {n, n});
    const Series sym = cpu.add(cpu.transpose(0, 1)).mul(0.5);
    const Series gpu = sym.to(pluss::pMPS);
    const auto e = la::eigh(gpu, false);
    const auto c = la::eigh(sym, false);
    REQUIRE(e.values.platform() == pluss::pMPS);
    REQUIRE(err(e.values, c.values) < 2e-4f * static_cast<float>(n));
    const Series rec = e.vectors.mul(e.values.unsqueeze(0)).matmul(e.vectors.transpose(0, 1));
    REQUIRE(err(rec, gpu) < 2e-4f * static_cast<float>(n));
  }
  // A rank-deficient matrix still has orthonormal factors.
  const Series flat = pluss::make_series(std::vector<float>{1, 2, 3, 2, 4, 6, 3, 6, 9}, {3, 3}).to(pluss::pMPS);
  const auto d = la::svd(flat, true);
  REQUIRE(err(d.u.transpose(0, 1).matmul(d.u), pluss::series::eye(3, 3, pluss::ScalarType::Float32)) < 1e-4f);
  REQUIRE(err(d.u.mul(d.s.unsqueeze(0)).matmul(d.vh), flat) < 1e-4f);
}

TEST_CASE("MPS top-k of a few from long rows, atan2, angle, std and int64 scatter reductions match the CPU", "[sort][mps][scatter]") {
  using pluss::Series;
  if (!pluss::mps::is_ready()) {
    SUCCEED("MPS runtime unavailable on this host");
    return;
  }
  for (std::int64_t len : {4096, 5000, 70001}) {
    for (std::int64_t k : {1, 3, 16}) {
      for (std::int64_t rows : {1, 3}) {
        std::vector<float> data(static_cast<std::size_t>(rows * len));
        for (std::size_t i = 0; i < data.size(); ++i) data[i] = static_cast<float>((i * 2654435761u) % 997) - 400.0f;  // many ties
        data[7] = std::numeric_limits<float>::quiet_NaN();
        const Series cpu = pluss::make_series(data, {rows, len});
        for (bool largest : {true, false}) {
          INFO("len " << len << " k " << k << " rows " << rows << " largest " << largest);
          const auto want = cpu.topk_pair(k, 1, largest);
          const auto got = cpu.to(pluss::pMPS).topk_pair(k, 1, largest);
          const auto wv = want.first.flatten(0, -1).items<float>();
          const auto gv = got.first.to(pluss::pCPU).flatten(0, -1).items<float>();
          const auto gi = got.second.to(pluss::pCPU).flatten(0, -1).items<std::int64_t>();
          REQUIRE(wv.size() == gv.size());
          for (std::size_t i = 0; i < wv.size(); ++i) {
            if (std::isnan(wv[i])) REQUIRE(std::isnan(gv[i])); else REQUIRE(wv[i] == gv[i]);
            const std::int64_t row = static_cast<std::int64_t>(i) / k;
            const float at = data[static_cast<std::size_t>(row * len + gi[i])];
            if (std::isnan(gv[i])) REQUIRE(std::isnan(at)); else REQUIRE(at == gv[i]);
          }
        }
      }
    }
  }
  const Series a = pluss::make_series(std::vector<float>{0.0f, -0.0f, 0.0f, -0.0f, 1.0f, -1.0f, 2.0f, -2.0f}, {8});
  const Series b = pluss::make_series(std::vector<float>{0.0f, 0.0f, -0.0f, -0.0f, -0.0f, 0.0f, 1.0f, 1.0f}, {8});
  const auto want = a.atan2(b).items<float>();
  const auto got = a.to(pluss::pMPS).atan2(b.to(pluss::pMPS)).to(pluss::pCPU).items<float>();
  for (std::size_t i = 0; i < want.size(); ++i) { INFO(i); REQUIRE(std::fabs(want[i] - got[i]) <= 1e-6f); REQUIRE(std::signbit(want[i]) == std::signbit(got[i])); }
  REQUIRE(a.to(pluss::pMPS).angle().to(pluss::pCPU).items<float>() == a.angle().items<float>());
  const Series big = pluss::make_series(std::vector<float>{1e30f, -1e30f, 3e30f, 2e30f}, {4});
  const auto s = big.to(pluss::pMPS).std(true).to(pluss::pCPU).item<float>();
  REQUIRE(std::isfinite(s));
  REQUIRE(std::fabs(s - big.std(true).item<float>()) <= 1e-5f * big.std(true).item<float>());
  const Series idx = pluss::make_series(std::vector<std::int64_t>{0, 1, 0, 1, 2, 0}, {6});
  const Series src = pluss::make_series(std::vector<std::int64_t>{3, -4, 5, 6, -7, 1LL << 40}, {6});
  const Series base = pluss::make_series(std::vector<std::int64_t>{2, 2, 2, 9}, {4});
  for (const char* reduce : {"amax", "amin", "prod"}) {
    for (bool include_self : {true, false}) {
      INFO(reduce << " " << include_self);
      const auto w = base.scatter_reduce(0, idx, src, reduce, include_self).items<std::int64_t>();
      const auto g = base.to(pluss::pMPS).scatter_reduce(0, idx.to(pluss::pMPS), src.to(pluss::pMPS), reduce, include_self).to(pluss::pCPU).items<std::int64_t>();
      REQUIRE(w == g);
    }
  }
}

TEST_CASE("CUDA top-k, kthvalue, take, flip and unsorted unique match the CPU", "[cuda][sort][select]") {
  using pluss::Series;
  if (!pluss::cuda::is_ready()) {
    SUCCEED("CUDA runtime unavailable on this host");
    return;
  }
  for (std::int64_t len : {8192, 10000, 70001}) {
    for (std::int64_t k : {1, 7, 128}) {
      std::vector<float> data(static_cast<std::size_t>(2 * len));
      for (std::size_t i = 0; i < data.size(); ++i) data[i] = static_cast<float>((i * 2654435761u) % 997) - 400.0f;
      const Series cpu = pluss::make_series(data, {2, len});
      const Series gpu = cpu.to(pluss::pCUDA);
      INFO("len " << len << " k " << k);
      for (bool largest : {true, false}) {
        const auto want = cpu.topk_pair(k, 1, largest).first.flatten(0, -1).items<float>();
        const auto got = gpu.topk_pair(k, 1, largest).first.to(pluss::pCPU).flatten(0, -1).items<float>();
        REQUIRE(want == got);
      }
      const auto wk = cpu.kthvalue(k, 1).flatten(0, -1).items<float>();
      const auto gk = gpu.kthvalue(k, 1).to(pluss::pCPU).flatten(0, -1).items<float>();
      REQUIRE(wk == gk);
    }
  }
  const Series v = pluss::make_series(std::vector<float>{5, 3, 5, 1, 3, 9, 1}, {7});
  REQUIRE(v.to(pluss::pCUDA).unique(false).to(pluss::pCPU).items<float>() == v.unique(false).items<float>());
  const Series ids = pluss::make_series(std::vector<std::int64_t>{6, 0, -1, 3}, {4});
  REQUIRE(v.to(pluss::pCUDA).take(ids.to(pluss::pCUDA)).to(pluss::pCPU).items<float>() == v.take(ids).items<float>());
  const Series m = pluss::make_series(std::vector<float>{1, 2, 3, 4, 5, 6}, {2, 3});
  REQUIRE(m.to(pluss::pCUDA).flip(1).to(pluss::pCPU).flatten(0, -1).items<float>() == m.flip(1).flatten(0, -1).items<float>());
  REQUIRE(m.to(pluss::pCUDA).flip(0).to(pluss::pCPU).flatten(0, -1).items<float>() == m.flip(0).flatten(0, -1).items<float>());
}

TEST_CASE("CUDA half-precision casts, sort family and det match the CPU", "[cuda][half]") {
  using pluss::Series;
  if (!pluss::cuda::is_ready()) {
    SUCCEED("CUDA runtime unavailable on this host");
    return;
  }
  const std::vector<float> values{0.0f, -0.0f, 1.0f, -2.5f, 65504.0f, 1e-7f, 3.14159f, 1e5f, -1e-3f, 0.333333f, 1.0f / 3.0f, 12345.678f};
  const Series wide = pluss::make_series(values, {3, 4});
  for (const auto dtype : {pluss::ScalarType::Float16, pluss::ScalarType::BFloat16}) {
    const Series cpu = wide.to(dtype);
    const Series gpu = wide.to(pluss::pCUDA).to(dtype);  // Float32 -> half on the device
    REQUIRE(gpu.scalar_type() == dtype);
    REQUIRE(gpu.to(pluss::pCPU).to(pluss::ScalarType::Float32).flatten(0, -1).items<float>() ==
            cpu.to(pluss::ScalarType::Float32).flatten(0, -1).items<float>());
    // half -> Float32, Float64 and Int32 on the device
    REQUIRE(cpu.to(pluss::pCUDA).to(pluss::ScalarType::Float32).to(pluss::pCPU).flatten(0, -1).items<float>() ==
            cpu.to(pluss::ScalarType::Float32).flatten(0, -1).items<float>());
    REQUIRE(cpu.to(pluss::pCUDA).to(pluss::ScalarType::Float64).to(pluss::pCPU).flatten(0, -1).items<double>() ==
            cpu.to(pluss::ScalarType::Float64).flatten(0, -1).items<double>());
    // between the two half types
    const auto other = dtype == pluss::ScalarType::Float16 ? pluss::ScalarType::BFloat16 : pluss::ScalarType::Float16;
    REQUIRE(cpu.to(pluss::pCUDA).to(other).to(pluss::pCPU).to(pluss::ScalarType::Float32).flatten(0, -1).items<float>() ==
            cpu.to(other).to(pluss::ScalarType::Float32).flatten(0, -1).items<float>());

    const Series ref = cpu.to(pluss::ScalarType::Float32);
    const Series dev = cpu.to(pluss::pCUDA);
    {
      const auto got_sorted = dev.sort(1, false, false).to(pluss::pCPU).to(pluss::ScalarType::Float32).flatten(0, -1).items<float>();
      const auto want_sorted = ref.sort(1, false, false).flatten(0, -1).items<float>();
      std::string seen;
      for (std::size_t i = 0; i < got_sorted.size(); ++i) seen += std::to_string(got_sorted[i]) + "/" + std::to_string(want_sorted[i]) + " ";
      INFO("device/cpu: " << seen);
    }
    REQUIRE(dev.sort(1, false, false).to(pluss::pCPU).to(pluss::ScalarType::Float32).flatten(0, -1).items<float>() ==
            ref.sort(1, false, false).flatten(0, -1).items<float>());
    REQUIRE(dev.argsort(1, false, false).to(pluss::pCPU).flatten(0, -1).items<std::int64_t>() ==
            ref.argsort(1, false, false).flatten(0, -1).items<std::int64_t>());
    REQUIRE(dev.topk(2, 1, true, true).to(pluss::pCPU).to(pluss::ScalarType::Float32).flatten(0, -1).items<float>() ==
            ref.topk(2, 1, true, true).flatten(0, -1).items<float>());
    REQUIRE(dev.kthvalue(2, 1, false).to(pluss::pCPU).to(pluss::ScalarType::Float32).flatten(0, -1).items<float>() ==
            ref.kthvalue(2, 1, false).flatten(0, -1).items<float>());

    const Series sq = pluss::make_series(std::vector<double>{5.0, 1.0, 0.0, 2.0}, {2, 2}).to(dtype);
    const double want = pluss::subsp::linearalg::det(sq.to(pluss::ScalarType::Float32)).item<float>();
    const double got = pluss::subsp::linearalg::det(sq.to(pluss::pCUDA)).to(pluss::pCPU).to(pluss::ScalarType::Float32).item<float>();
    REQUIRE(std::fabs(got - want) <= 1e-2);
  }
}

TEST_CASE("Float16 conversion keeps subnormal values", "[half][convert]") {
  using pluss::Series;
  const Series wide = pluss::make_series(std::vector<float>{1e-7f, 3e-5f, 6e-5f, 6.1035156e-5f, -1e-7f, 5.9604645e-8f, 2e-8f}, {7});
  const auto back = wide.to(pluss::ScalarType::Float16).to(pluss::ScalarType::Float32).items<float>();
  const std::vector<float> want{1.1920929e-7f, 2.9981136e-5f, 6.0021877e-5f, 6.1035156e-5f, -1.1920929e-7f, 5.9604645e-8f, 0.0f};
  REQUIRE(back.size() == want.size());
  for (std::size_t i = 0; i < want.size(); ++i) REQUIRE(back[i] == want[i]);
}
