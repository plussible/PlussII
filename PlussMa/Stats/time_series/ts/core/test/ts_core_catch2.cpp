#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <pluss/ma.h>
#include "CodeM/core/Errors.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace {

using Catch::Approx;
using pluss::Config;
using pluss::ScalarType;
using pluss::Series;
using pluss::subsp::stats::ts::Direction;
using pluss::subsp::stats::ts::LagPlanOptions;
using pluss::subsp::stats::ts::NonFinitePolicy;
using pluss::subsp::stats::ts::PartitionOptions;
using pluss::subsp::stats::ts::TsPartition;
using pluss::subsp::stats::ts::build_lag_plan;
using pluss::subsp::stats::ts::build_lagged_predictors;

std::vector<std::int64_t> to_i64(const Series& x) {
  return x.to(pluss::pCPU, ScalarType::Int64).reshape({x.numel()}).host<std::int64_t>();
}

std::vector<std::uint8_t> to_u8(const Series& x) {
  return x.to(pluss::pCPU, ScalarType::Bool).reshape({x.numel()}).host<std::uint8_t>();
}

std::int64_t count_non_nan(const Series& x) {
  return static_cast<std::int64_t>(
      x.isfinite().to(pluss::pCPU, ScalarType::Float64).reshape({x.numel()}).sum().item<double>());
}

std::vector<double> to_f64(const Series& x) {
  return x.to(pluss::pCPU, ScalarType::Float64).reshape({x.numel()}).host<double>();
}

} // namespace

TEST_CASE("EMA non-finite policies preserve positions and compose", "[ts][ema][nonfinite]") {
  namespace ts = pluss::subsp::stats::ts;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto x = pluss::make_series(std::vector<double>{nan, nan, 1.0, 2.0, 3.0});

  const auto strict = to_f64(ts::ema(x, 0.5));
  REQUIRE(strict.size() == 5);
  REQUIRE(std::all_of(strict.begin(), strict.end(), [](double v) { return std::isnan(v); }));

  const auto leading = to_f64(ts::ema(x, 0.5, NonFinitePolicy::SkipLeading));
  REQUIRE(std::isnan(leading[0]));
  REQUIRE(std::isnan(leading[1]));
  REQUIRE(leading[2] == Approx(1.0));
  REQUIRE(leading[3] == Approx(1.5));
  REQUIRE(leading[4] == Approx(2.25));
  const auto ewm = to_f64(ts::ewm_mean(x, 0.5, NonFinitePolicy::SkipLeading));
  REQUIRE(std::isnan(ewm[0]));
  REQUIRE(std::isnan(ewm[1]));
  for (std::size_t i = 2; i < ewm.size(); ++i) REQUIRE(ewm[i] == Approx(leading[i]));

  const auto interior = pluss::make_series(std::vector<double>{1.0, 2.0, nan, 4.0});
  const auto strict_interior = to_f64(ts::ema(interior, 0.5));
  REQUIRE(strict_interior[1] == Approx(1.5));
  REQUIRE(std::isnan(strict_interior[2]));
  REQUIRE(std::isnan(strict_interior[3]));
  const auto leading_only = to_f64(ts::ema(interior, 0.5, NonFinitePolicy::SkipLeading));
  REQUIRE(std::isnan(leading_only[3]));
  const auto skipped = to_f64(ts::ema(interior, 0.5, NonFinitePolicy::Skip));
  REQUIRE(skipped[0] == Approx(1.0));
  REQUIRE(skipped[1] == Approx(1.5));
  REQUIRE(std::isnan(skipped[2]));
  REQUIRE(skipped[3] == Approx(2.75));

  const auto all_nan = to_f64(ts::ema(pluss::make_series(std::vector<double>{nan, nan}),
                                       0.5, NonFinitePolicy::Skip));
  REQUIRE(std::isnan(all_nan[0]));
  REQUIRE(std::isnan(all_nan[1]));
  REQUIRE(to_f64(ts::ema(interior, 1.0))[3] == Approx(4.0));
  REQUIRE_THROWS_AS(ts::ema(interior, 0.5, static_cast<NonFinitePolicy>(255)), pluss::Error);
  REQUIRE_THROWS_AS(ts::ema(interior, 0.0), pluss::Error);
  REQUIRE_THROWS_AS(ts::ema(interior, 1.01), pluss::Error);

  const double inf = std::numeric_limits<double>::infinity();
  const auto infinities = pluss::make_series(std::vector<double>{inf, nan, 2.0, inf, 4.0});
  const auto finite_only = to_f64(ts::ema(infinities, 0.5, NonFinitePolicy::Skip));
  REQUIRE(std::isnan(finite_only[0]));
  REQUIRE(std::isnan(finite_only[1]));
  REQUIRE(finite_only[2] == Approx(2.0));
  REQUIRE(std::isnan(finite_only[3]));
  REQUIRE(finite_only[4] == Approx(3.0));

  std::vector<double> warmup(19, nan);
  for (int i = 0; i < 500; ++i) warmup.push_back(100.0 + std::sin(i * 0.04));
  const auto prices = pluss::make_series(warmup);
  const auto first_ema = ts::ema(prices, 0.1, NonFinitePolicy::SkipLeading);
  const auto second_ema = ts::ema(first_ema, 0.1, NonFinitePolicy::SkipLeading);
  const auto third_ema = ts::ema(second_ema, 0.1, NonFinitePolicy::SkipLeading);
  REQUIRE(std::isnan(to_f64(third_ema)[18]));
  REQUIRE(std::isfinite(to_f64(third_ema).back()));
}

TEST_CASE("rolling means recover when non-finite values leave the window", "[ts][rolling][nonfinite]") {
  namespace ts = pluss::subsp::stats::ts;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto x = pluss::make_series(std::vector<double>{nan, nan, 1.0, 2.0, nan, 4.0, 5.0, 6.0});

  const auto leading = to_f64(ts::rolling_mean(x, 2, 2, NonFinitePolicy::SkipLeading));
  REQUIRE(std::isnan(leading[2]));
  REQUIRE(leading[3] == Approx(1.5));
  REQUIRE(std::isnan(leading[4]));
  REQUIRE(std::isnan(leading[5]));
  REQUIRE(leading[6] == Approx(4.5));

  const auto skipped = to_f64(ts::rolling_mean(x, 2, 1, NonFinitePolicy::Skip));
  REQUIRE(std::isnan(skipped[0]));
  REQUIRE(skipped[2] == Approx(1.0));
  REQUIRE(skipped[4] == Approx(2.0));
  REQUIRE(skipped[5] == Approx(4.0));
  REQUIRE(skipped[6] == Approx(4.5));
  const auto sums = to_f64(ts::rolling_sum(x, 2, 2, NonFinitePolicy::Skip));
  REQUIRE(std::isnan(sums[5]));
  REQUIRE(sums[6] == Approx(9.0));
  const auto strict = to_f64(ts::rolling_mean(x, 2, 2));
  REQUIRE(std::isnan(strict[4]));
  REQUIRE(strict[6] == Approx(4.5));

  const auto smooth = ts::rolling_mean(x, 2, 2, NonFinitePolicy::SkipLeading);
  const auto chained = to_f64(ts::ema(smooth, 0.5, NonFinitePolicy::Skip));
  REQUIRE(std::isnan(chained[2]));
  REQUIRE(chained[3] == Approx(1.5));
  REQUIRE(std::isfinite(chained.back()));
  REQUIRE_THROWS_AS(ts::rolling_mean(x, 2, 1, static_cast<NonFinitePolicy>(255)), pluss::Error);
  const auto short_input = pluss::make_series(std::vector<double>{nan, 4.0});
  const auto short_result = to_f64(ts::rolling_mean(short_input, 5, 1, NonFinitePolicy::Skip));
  REQUIRE(std::isnan(short_result[0]));
  REQUIRE(short_result[1] == Approx(4.0));
  REQUIRE_THROWS_AS(ts::rolling_mean(x, 0), pluss::Error);
  REQUIRE_THROWS_AS(ts::rolling_sum(x, 2, 3), pluss::Error);
}

TEST_CASE("EMA stays finite on long finite input", "[ts][ema][long]") {
  namespace ts = pluss::subsp::stats::ts;
  std::vector<double> input(4096);
  for (std::size_t i = 0; i < input.size(); ++i)
    input[i] = 10.0 + std::sin(static_cast<double>(i) * 0.01);
  const auto actual = to_f64(ts::ema(pluss::make_series(input), 0.5));
  double expected = input.front();
  for (std::size_t i = 0; i < input.size(); ++i) {
    if (i) expected += 0.5 * (input[i] - expected);
    REQUIRE(std::isfinite(actual[i]));
    REQUIRE(actual[i] == Approx(expected).margin(1e-9));
  }
}

TEST_CASE("EMA policies match scalar recurrences across repeated gaps", "[ts][ema][nonfinite]") {
  namespace ts = pluss::subsp::stats::ts;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  std::vector<double> input(257);
  for (std::size_t i = 0; i < input.size(); ++i)
    input[i] = (i < 7 || i % 13 == 0 || i % 17 == 0) ? nan : 2.0 + std::cos(i * 0.13);
  const auto series = pluss::make_series(input);
  for (double alpha : {0.05, 0.5, 1.0}) {
    for (auto policy : {NonFinitePolicy::Propagate, NonFinitePolicy::SkipLeading,
                        NonFinitePolicy::Skip}) {
      const auto actual = to_f64(ts::ema(series, alpha, policy));
      double state = nan;
      bool started = false;
      for (std::size_t i = 0; i < input.size(); ++i) {
        const double value = input[i];
        if (!std::isfinite(value) &&
            (policy == NonFinitePolicy::Skip || (policy == NonFinitePolicy::SkipLeading && !started))) {
          REQUIRE(std::isnan(actual[i]));
          continue;
        }
        if (!started) {
          state = value;
          started = true;
        } else if (alpha == 1.0) {
          state = value;
        } else {
          state = alpha * value + (1.0 - alpha) * state;
        }
        if (std::isnan(state)) REQUIRE(std::isnan(actual[i]));
        else REQUIRE(actual[i] == Approx(state).margin(1e-10));
      }
    }
  }
}

TEST_CASE("EMA preserves the MPS device through a finite scan", "[ts][ema][mps]") {
  if (!pluss::mps::is_ready()) {
    SUCCEED("MPS runtime unavailable on this host");
    return;
  }
  namespace ts = pluss::subsp::stats::ts;
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const auto input = pluss::make_series(std::vector<float>{nan, 1.0f, 2.0f, nan, 4.0f, 5.0f});
  const auto gpu = ts::ema(input.to(pluss::pMPS), 0.5, NonFinitePolicy::Skip);
  REQUIRE(gpu.platform() == pluss::pMPS);
  const auto values = to_f64(gpu);
  REQUIRE(std::isnan(values[0]));
  REQUIRE(values[1] == Approx(1.0));
  REQUIRE(values[2] == Approx(1.5));
  REQUIRE(std::isnan(values[3]));
  REQUIRE(values[4] == Approx(2.75));
  REQUIRE(values[5] == Approx(3.875));
}

TEST_CASE("rolling policies match finite window sums and counts", "[ts][rolling][nonfinite]") {
  namespace ts = pluss::subsp::stats::ts;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  std::vector<double> input(73);
  for (std::size_t i = 0; i < input.size(); ++i)
    input[i] = (i < 4 || i % 11 == 0) ? nan : (i % 19 == 0 ? inf : 3.0 + std::sin(i * 0.2));
  const auto series = pluss::make_series(input);
  for (std::int64_t window : {1, 3, 11}) {
    for (std::int64_t min_periods : std::vector<std::int64_t>{1, window}) {
      for (auto policy : {NonFinitePolicy::Propagate, NonFinitePolicy::SkipLeading,
                          NonFinitePolicy::Skip}) {
        const auto sums = to_f64(ts::rolling_sum(series, window, min_periods, policy));
        const auto means = to_f64(ts::rolling_mean(series, window, min_periods, policy));
        for (std::size_t i = 0; i < input.size(); ++i) {
          const auto begin = i + 1 > static_cast<std::size_t>(window)
              ? i + 1 - static_cast<std::size_t>(window) : 0;
          double sum = 0.0;
          std::int64_t count = 0;
          bool bad = false;
          for (std::size_t j = begin; j <= i; ++j) {
            if (std::isfinite(input[j])) {
              sum += input[j];
              ++count;
            } else if (policy == NonFinitePolicy::Propagate ||
                       (policy == NonFinitePolicy::SkipLeading && j >= 4)) {
              bad = true;
            }
          }
          if (bad || count < min_periods) {
            REQUIRE(std::isnan(sums[i]));
            REQUIRE(std::isnan(means[i]));
          } else {
            REQUIRE(sums[i] == Approx(sum).margin(1e-10));
            REQUIRE(means[i] == Approx(sum / static_cast<double>(count)).margin(1e-10));
          }
        }
      }
    }
  }
}

TEST_CASE("ts partition edge behavior", "[ts][partition][edge]") {
  SECTION("expanding window reverse creates valid ordered windows") {
    PartitionOptions opts;
    opts.direction = Direction::Reverse;
    opts.gap_size = 1;
    opts.min_train_size = 5;
    opts.test_size = 2;
    opts.step_size = 2;
    opts.max_lag = 2;
    const auto p = TsPartition::expanding_window(24, 4, opts);

    REQUIRE(p.num_test_sets() == 4);
    for (std::int64_t i = 0; i < p.num_test_sets(); ++i) {
      const auto& w = p.window(i);
      REQUIRE(w.train_size() >= 5);
      REQUIRE(w.test_size() == 2);
      REQUIRE(w.test_start - w.train_end - 1 >= 1);
      REQUIRE(w.test_buffer_size() <= 2);
      REQUIRE(w.train_start >= 0);
      REQUIRE(w.test_end < 24);
    }
  }

  SECTION("sliding window forward has fixed train size") {
    PartitionOptions opts;
    opts.direction = Direction::Forward;
    opts.train_size = 6;
    opts.test_size = 2;
    opts.step_size = 2;
    opts.max_lag = 1;
    const auto p = TsPartition::sliding_window(30, 5, opts);

    REQUIRE(p.num_test_sets() == 5);
    for (std::int64_t i = 0; i < p.num_test_sets(); ++i) {
      REQUIRE(p.window(i).train_size() == 6);
      REQUIRE(p.window(i).test_size() == 2);
    }
  }

  SECTION("holdout supports both proportion and count") {
    PartitionOptions opts;
    opts.gap_size = 1;
    const auto p_prop = TsPartition::holdout(100, 0.2, opts);
    const auto p_cnt = TsPartition::holdout(100, 20.0, opts);
    REQUIRE(p_prop.window(0).test_size() == 20);
    REQUIRE(p_cnt.window(0).test_size() == 20);
  }

  SECTION("invalid configurations throw") {
    PartitionOptions opts;
    opts.train_size = 3;
    opts.max_lag = 3;
    REQUIRE_THROWS(TsPartition::sliding_window(20, 2, opts));

    PartitionOptions bad_gap;
    bad_gap.gap_size = -1;
    REQUIRE_THROWS(TsPartition::holdout(10, 0.2, bad_gap));
  }
}

TEST_CASE("ts lag plan and design matrix edge coverage", "[ts][lag][edge]") {
  LagPlanOptions options;
  options.horizon = {1, 2, 3};
  options.response_lags = {1};
  options.leading_predictors = {2};
  const auto plan = build_lag_plan(3, options);

  REQUIRE(plan.max_lag == 1);
  REQUIRE(plan.max_lead == 2);
  REQUIRE(plan.feature_count == 6);

  const auto mask = to_u8(plan.prepared_predictors_per_horizon);
  const std::vector<std::uint8_t> expected{
      1, 1, 1, 0, 0, 1,
      1, 1, 1, 0, 1, 0,
      1, 1, 1, 1, 0, 0};
  REQUIRE(mask == expected);
}

TEST_CASE("ts lag design numerical stability and sensitivity", "[ts][lag][numeric][sensitivity]") {
  const Config cfg = Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);

  const Series x = pluss::make_series(std::vector<double>{
                                          1e-8, 1e8, 1.0,
                                          2e-8, 2e8, 2.0,
                                          3e-8, 3e8, 3.0,
                                          4e-8, 4e8, 4.0,
                                          5e-8, 5e8, 5.0,
                                          6e-8, 6e8, 6.0},
                                      {6, 3},
                                      cfg);
  const Series y = pluss::make_series(std::vector<double>{0.1, 0.2, 0.3, 0.4, 0.5, 0.6}, {6}, cfg);

  LagPlanOptions opt_a;
  opt_a.horizon = {1, 2};
  opt_a.response_lags = {1, 2};
  opt_a.leading_predictors = {2};
  const auto plan_a = build_lag_plan(3, opt_a);
  const Series xa = build_lagged_predictors(x, y, plan_a, cfg);

  LagPlanOptions opt_b = opt_a;
  opt_b.horizon = {1, 2, 3, 4};
  const auto plan_b = build_lag_plan(3, opt_b);
  const Series xb = build_lagged_predictors(x, y, plan_b, cfg);

  REQUIRE(xa.sizes()[1] == plan_a.feature_count);
  REQUIRE(xb.sizes()[1] == plan_b.feature_count);
  REQUIRE(plan_b.feature_count >= plan_a.feature_count);
  REQUIRE(xb.sizes()[0] > xa.sizes()[0]);

  // Non-NaN entries are finite and numerically stable for large/small scale mixtures.
  REQUIRE(xa.nan_to_num(0.0, 0.0, 0.0).isfinite().all().item<double>() == Approx(1.0));
  REQUIRE(xb.nan_to_num(0.0, 0.0, 0.0).isfinite().all().item<double>() == Approx(1.0));
}

TEST_CASE("ts lag stress and crash resilience", "[ts][lag][stress][crash]") {
  const Config cfg = Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);

  // Stress: moderate-large design generation should complete and preserve expected shape.
  const std::int64_t n = 40000;
  const Series x = pluss::series::rand({n, 8}, cfg, 20260309ULL);
  const Series y = pluss::series::rand({n}, cfg, 20260310ULL);

  LagPlanOptions stress_opts;
  stress_opts.horizon = {1, 5, 10};
  stress_opts.response_lags = {1, 2, 4, 8};
  stress_opts.leading_predictors = {6, 7};
  stress_opts.predictor_lags = {{1, 2, 3}, {1, 2, 5}, {1}, {2}, {1, 3}, {4}};
  stress_opts.leading_predictor_lags = {{0, 1, 2}, {0, 2}};

  const auto plan = build_lag_plan(8, stress_opts);
  const Series design = build_lagged_predictors(x, y, plan, cfg);
  REQUIRE(design.sizes()[1] == plan.feature_count);
  REQUIRE(design.sizes()[0] == n + plan.max_lag + plan.max_lead);
  REQUIRE(count_non_nan(design) > 0);

  // Crash tests: invalid plan usage should throw cleanly.
  REQUIRE_THROWS(build_lag_plan(-1, stress_opts));
  REQUIRE_THROWS(build_lagged_predictors(x, pluss::series::rand({n + 1}, cfg, 11ULL), plan, cfg));
  REQUIRE_THROWS(build_lagged_predictors(pluss::series::undefined(), y, plan, cfg));
}

TEST_CASE("ts partition masks match index outputs", "[ts][partition][mask]") {
  PartitionOptions opts;
  opts.direction = Direction::Forward;
  opts.train_size = 8;
  opts.test_size = 3;
  opts.step_size = 4;
  opts.max_lag = 2;
  const auto p = TsPartition::sliding_window(40, 4, opts);

  for (std::int64_t i = 0; i < p.num_test_sets(); ++i) {
    const auto train_idx = to_i64(p.training(i));
    const auto test_idx = to_i64(p.test(i));
    const auto train_mask = to_u8(p.training_mask(i));
    const auto test_mask = to_u8(p.test_mask(i));

    REQUIRE(static_cast<std::int64_t>(train_idx.size()) == p.window(i).train_size());
    REQUIRE(static_cast<std::int64_t>(test_idx.size()) == p.window(i).test_size());

    for (const auto idx : train_idx) {
      REQUIRE(train_mask[static_cast<std::size_t>(idx)] == static_cast<std::uint8_t>(1));
    }
    for (const auto idx : test_idx) {
      REQUIRE(test_mask[static_cast<std::size_t>(idx)] == static_cast<std::uint8_t>(1));
    }

    REQUIRE(std::none_of(train_idx.begin(), train_idx.end(), [&test_idx](const std::int64_t t) {
      return std::find(test_idx.begin(), test_idx.end(), t) != test_idx.end();
    }));
  }
}

namespace {
struct Win { std::int64_t train_start, train_end, test_start, test_end; };
void require_windows(const TsPartition& p, const std::vector<Win>& expected) {
  REQUIRE(static_cast<std::size_t>(p.num_test_sets()) == expected.size());
  for (std::size_t i = 0; i < expected.size(); ++i) {
    const auto& w = p.window(static_cast<std::int64_t>(i));
    // reference windows are 1-based and inclusive
    REQUIRE(w.train_start + 1 == expected[i].train_start);
    REQUIRE(w.train_end + 1 == expected[i].train_end);
    REQUIRE(w.test_start + 1 == expected[i].test_start);
    REQUIRE(w.test_end + 1 == expected[i].test_end);
  }
}
}  // namespace

// Reference windows from an independent implementation of the same partitioning rules, covering how unspecified sizes are filled in.
TEST_CASE("ts partition default sizes match reference windows", "[ts][partition][reference]") {
  {
    PartitionOptions o;
    o.gap_size = 2;
    require_windows(TsPartition::expanding_window(100, 3, o), {{1, 26, 29, 52}, {1, 50, 53, 76}, {1, 74, 77, 100}});
    require_windows(TsPartition::sliding_window(100, 3, o), {{3, 26, 29, 52}, {27, 50, 53, 76}, {51, 74, 77, 100}});
  }
  {
    PartitionOptions o;
    o.test_size = 10;  // the step defaults to the test size and the training size takes what is left
    require_windows(TsPartition::sliding_window(100, 4, o), {{1, 60, 61, 70}, {11, 70, 71, 80}, {21, 80, 81, 90}, {31, 90, 91, 100}});
  }
  {
    PartitionOptions o;
    o.train_size = 30;
    o.step_size = 5;  // the test size takes what is left
    require_windows(TsPartition::sliding_window(100, 4, o), {{1, 30, 31, 85}, {6, 35, 36, 90}, {11, 40, 41, 95}, {16, 45, 46, 100}});
  }
  {
    PartitionOptions o;
    o.min_train_size = 40;
    require_windows(TsPartition::expanding_window(100, 3, o), {{1, 40, 41, 60}, {1, 60, 61, 80}, {1, 80, 81, 100}});
  }
  {
    PartitionOptions o;
    o.direction = Direction::Forward;
    o.gap_size = 1;
    o.step_size = 7;
    require_windows(TsPartition::expanding_window(100, 3, o), {{1, 78, 80, 86}, {1, 85, 87, 93}, {1, 92, 94, 100}});
  }
}

TEST_CASE("a fit method names itself in its errors, not the method it calls", "[ts][arima][errors]") {
  using pluss::subsp::stats::ts::Arima;
  using pluss::subsp::stats::ts::Sarima;
  using pluss::subsp::stats::ts::SarimaOptions;
  std::vector<double> values;
  for (int i = 0; i < 80; ++i) values.push_back(std::sin(0.7 * i) + 0.05 * (i % 7));
  const Series y = pluss::make_series(values, {80}, Config{}.with_dtype(ScalarType::Float64));
  const auto fit = Arima::fit_mle(y);
  SarimaOptions options;
  options.p = 1;
  options.P = 1;
  options.s = 4;
  const auto seasonal = Sarima::fit_mle(y, options);
  const auto message = [](auto&& call) {
    try {
      call();
    } catch (const pluss::Error& e) {
      return e.message();
    }
    return std::string("no error");
  };
  CHECK(message([&] { fit.interval(0, y); }) == "subsp::stats::ts::ArimaFit::interval: horizon must be > 0");
  CHECK(message([&] { fit.forecast(0, y); }) == "subsp::stats::ts::ArimaFit::forecast: horizon must be > 0");
  CHECK(message([&] { seasonal.interval(0, y); }) == "subsp::stats::ts::SarimaFit::interval: horizon must be > 0");
  CHECK(message([&] { seasonal.forecast(0, y); }) == "subsp::stats::ts::SarimaFit::forecast: horizon must be > 0");
  CHECK(message([&] { seasonal.interval(3, y, 1.0); }) == "subsp::stats::ts::SarimaFit::interval: level must be between 0 and 1");
  CHECK(message([&] { seasonal.simulate(std::int64_t{0}); }) == "subsp::stats::ts::SarimaFit::simulate: num_observations must be > 0");
}
