// One value has no sample spread: the formula divides 0 by (1 - 1), which is 0/0, so the sample variance, standard
// deviation, standard error and covariance of one value are NaN. NaN is a value, so the result is present, not null.
// Dividing by the number of values instead (ddof 0) gives 0/1 = 0. A result is null only when there is no value at all,
// or fewer values than a min_count the caller asked for. These tests walk every path that computes a spread.
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "pluss/pluss.h"

using pluss::kindle::Axis;
using pluss::kindle::Catalog;
using pluss::kindle::CatalogReduceOptions;
using pluss::kindle::Stream;
using pluss::scribble::Slot;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::table::StatisticOptions;
using pluss::table::WindowOptions;
using pluss::table::WindowStatistic;

namespace {

double value_at(const Shelf& s, std::int64_t i) {
  return s.as_series().to(pluss::codem::ScalarType::Float64).host<double>()[static_cast<std::size_t>(i)];
}
bool present_at(const Shelf& s, std::int64_t i) {
  return s.notnull().as_series().host<bool>()[static_cast<std::size_t>(i)];
}
bool nan_at(const Shelf& s, std::int64_t i = 0) { return present_at(s, i) && std::isnan(value_at(s, i)); }
bool zero_at(const Shelf& s, std::int64_t i = 0) { return present_at(s, i) && value_at(s, i) == 0.0; }
bool null_at(const Shelf& s, std::int64_t i = 0) { return !present_at(s, i); }

Shelf numbers(std::vector<double> v) { return Shelf(pluss::make_series(v)); }

const StatisticOptions sample{};                    // ddof 1, min_count 1
const StatisticOptions population{0, 1};            // ddof 0
const StatisticOptions two_wanted{1, 2};            // min_count 2

}  // namespace

TEST_CASE("Shelf: the spread of one value", "[spread]") {
  const Shelf one = numbers({3.0});
  CHECK(nan_at(one.var().shelf()));
  CHECK(nan_at(one.std().shelf()));
  CHECK(zero_at(one.var(false).shelf()));
  CHECK(nan_at(one.var(sample).shelf()));
  CHECK(nan_at(one.std(sample).shelf()));
  CHECK(nan_at(one.se(pluss::table::ErrorTarget::Mean, sample).shelf()));
  CHECK(zero_at(one.var(population).shelf()));
  CHECK(zero_at(one.std(population).shelf()));
  CHECK(null_at(one.var(two_wanted).shelf()));
  CHECK(nan_at(one.covar(one).shelf()));
  CHECK(zero_at(one.covar(one, population).shelf()));
  CHECK(null_at(one.covar(one, two_wanted).shelf()));
}

TEST_CASE("Stream and Slot: the spread of one value", "[spread]") {
  const Stream stream(pluss::make_series({3.0}));
  const Slot slot(pluss::make_series({3.0}));
  CHECK(nan_at(stream.var(sample).stream().to_shelf()));
  CHECK(nan_at(stream.std(sample).stream().to_shelf()));
  CHECK(nan_at(stream.se(pluss::table::ErrorTarget::Mean, sample).stream().to_shelf()));
  CHECK(nan_at(stream.covar(stream).stream().to_shelf()));
  CHECK_FALSE(slot.var(sample).is_null());
  CHECK(std::isnan(slot.var().to_dbl()));
  CHECK(std::isnan(slot.var(sample).to_dbl()));
  CHECK(std::isnan(slot.std(sample).to_dbl()));
  CHECK(std::isnan(slot.se(pluss::table::ErrorTarget::Mean, sample).to_dbl()));
  CHECK(std::isnan(slot.covar(slot).to_dbl()));
  CHECK(slot.var(population).to_dbl() == 0.0);
  CHECK(slot.var(two_wanted).is_null());
}

TEST_CASE("DataFrame: the spread of one value along either axis", "[spread]") {
  const DataFrame one_case({{"x", numbers({3.0})}, {"y", numbers({5.0})}});
  const DataFrame one_feature({{"x", numbers({3.0, 4.0})}});
  for (const auto& [frame, axis] : {std::pair{one_case, pluss::table::Axis::Case},
                                    std::pair{one_feature, pluss::table::Axis::Feature}}) {
    CAPTURE(static_cast<int>(axis));
    CHECK(nan_at(frame.var(axis)));
    CHECK(nan_at(frame.std(axis)));
    CHECK(nan_at(frame.var(axis, sample)));
    CHECK(nan_at(frame.std(axis, sample)));
    CHECK(nan_at(frame.se(axis, pluss::table::ErrorTarget::Mean, sample)));
    CHECK(zero_at(frame.var(axis, population)));
    CHECK(null_at(frame.var(axis, two_wanted)));
  }
  const auto covariance = one_case.covar();
  CHECK(nan_at(covariance.features("x"), 0));
  CHECK(nan_at(covariance.features("y"), 0));
  CHECK(zero_at(one_case.covar(population).features("y"), 0));
}

TEST_CASE("Windows: a window holding one value", "[spread][window]") {
  const Shelf x = numbers({1.0, 4.0, 9.0});
  for (const auto statistic : {WindowStatistic::Var, WindowStatistic::Std}) {
    CAPTURE(static_cast<int>(statistic));
    const Shelf pairs = x.ts().rolling(std::int64_t{2}, statistic);
    CHECK(nan_at(pairs, 0));
    CHECK(value_at(pairs, 1) > 0.0);
    const Shelf singles = x.ts().rolling(std::int64_t{1}, statistic);
    CHECK(nan_at(singles, 0));
    CHECK(nan_at(singles, 2));
    CHECK(zero_at(x.ts().rolling(std::int64_t{1}, statistic, WindowOptions{.ddof = 0}), 2));
    CHECK(nan_at(x.ts().expanding(statistic), 0));
    CHECK(nan_at(x.ts().grouped(Shelf(pluss::make_series({0.0, 1.0, 1.0})), 2, statistic), 0));
    CHECK(nan_at(x.ts().ewm(0.5, statistic), 0));
    CHECK(nan_at(x.ts().ewm(0.5, statistic, /*adjusted=*/false), 0));
    CHECK(zero_at(x.ts().ewm(0.5, statistic, true, /*bias_corrected=*/false), 0));
    // alpha 1 keeps only the newest value, so every position holds one value
    CHECK(nan_at(x.ts().ewm(1.0, statistic), 2));
  }
  const Shelf sem = x.ts().rolling(std::int64_t{3}, WindowStatistic::Sem);
  CHECK(nan_at(sem, 0));
  CHECK(value_at(sem, 1) > 0.0);
  CHECK(nan_at(x.ts().rolling(std::int64_t{1}, WindowStatistic::Sem), 1));
  CHECK(null_at(x.ts().rolling(std::int64_t{2}, WindowStatistic::Var, WindowOptions{.min_count = 2}), 0));

  const Shelf when(pluss::timeline::from_epoch({0, 1'000'000'000, 2'000'000'000}, {3}, "UTC"));
  CHECK(nan_at(x.ts().rolling(when, "1ns", WindowStatistic::Var), 1));
}

TEST_CASE("Groups: a group holding one value", "[spread][group]") {
  const DataFrame frame({{"g", numbers({0.0, 1.0, 1.0})}, {"x", numbers({1.0, 4.0, 9.0})}});
  for (const DataFrame& result : {frame.group().by("g").var(), frame.group().by("g").std()}) {
    const Shelf x = result.features(result.features().back());
    CHECK(nan_at(x, 0));
    CHECK(value_at(x, 1) > 0.0);
  }
  const Stream values(pluss::make_series({1.0, 4.0, 9.0}));
  const Stream keys(pluss::make_series({0.0, 1.0, 1.0}));
  for (const Catalog& result : {values.group().by(keys).var(), values.group().by(keys).std()}) {
    const Shelf x = result.keys(result.keys().back()).to_shelf();
    CHECK(nan_at(x, 0));
    CHECK(value_at(x, 1) > 0.0);
  }
}

TEST_CASE("Catalog: a position only one stream reaches", "[spread][catalog]") {
  const Catalog ragged(std::vector<std::pair<std::string, Stream>>{
      {"a", Stream(pluss::make_series({1.0, 2.0}))}, {"b", Stream(pluss::make_series({3.0}))}});
  CatalogReduceOptions by_key;
  by_key.axis = Axis::Key;
  CHECK(nan_at(ragged.var(by_key).to_shelf(), 1));
  CHECK(nan_at(ragged.std(by_key).to_shelf(), 1));
  by_key.unbiased = false;
  CHECK(zero_at(ragged.var(by_key).to_shelf(), 1));
  CHECK(nan_at(ragged.var(Axis::Entry).to_shelf(), 1));  // stream "b" has one value
}

TEST_CASE("Rolling feature blocks: the first window holds one value", "[spread][window]") {
  const Shelf x = numbers({1.0, 4.0, 9.0});
  const std::vector<std::int64_t> windows{2};
  pluss::table::TsRollingBlockOptions options;
  options.include_var = true;
  const DataFrame block = x.ts().rolling_block(windows, options);
  for (const char* name : {"roll_std_w2", "roll_var_w2"}) {
    CAPTURE(name);
    CHECK(nan_at(block.features(name), 0));
    CHECK(value_at(block.features(name), 1) > 0.0);
  }
  options.min_periods = 2;
  CHECK(null_at(x.ts().rolling_block(windows, options).features("roll_var_w2"), 0));
}

// The adjusted exponential weights grow like (1 / (1 - alpha)) ^ position. Summed in one pass they overflow a double
// after about 700 / -log(1 - alpha) rows, which left the mean infinite and then NaN. The running recursion
// (sum = beta * sum + x, weight = beta * weight + 1) never grows, so it is the reference here.
TEST_CASE("ewm over a long series stays finite and equals the running recursion", "[ewm][long]") {
  constexpr std::int64_t n = 30000;
  constexpr double alpha = 0.1;
  std::vector<double> values(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) values[static_cast<std::size_t>(i)] = std::sin(static_cast<double>(i) * 0.01) * 10.0 + 3.0;
  const Shelf source(pluss::make_series(values));

  const auto mean = source.ts().ewm(alpha).as_series().to(pluss::codem::ScalarType::Float64).host<double>();
  double numerator = 0.0, weight = 0.0, worst = 0.0;
  for (std::int64_t i = 0; i < n; ++i) {
    numerator = (1.0 - alpha) * numerator + values[static_cast<std::size_t>(i)];
    weight = (1.0 - alpha) * weight + 1.0;
    REQUIRE(std::isfinite(mean[static_cast<std::size_t>(i)]));
    worst = std::max(worst, std::abs(mean[static_cast<std::size_t>(i)] - numerator / weight));
  }
  CHECK(worst < 1e-9);

  const auto spread = source.ts().ewm(alpha, WindowStatistic::Std).as_series().to(pluss::codem::ScalarType::Float64).host<double>();
  for (std::int64_t i = 1; i < n; ++i) CHECK(std::isfinite(spread[static_cast<std::size_t>(i)]));
}

TEST_CASE("distinct values that differ after the twelfth digit stay distinct", "[distinct][identity]") {
  using pluss::table::Shelf;
  const double base = 123456.789012345;
  const double next = std::nextafter(base, 1.0e9);  // one step above, same twelve leading digits
  const Shelf values(pluss::make_series(std::vector<double>{base, next, base, -0.0, 0.0}));

  CHECK(values.ndistinct().to_int() == 3);
  CHECK(values.distinct().size() == 3);
  const auto duplicated = values.duplicated().as_series().host<bool>();
  CHECK_FALSE(duplicated[1]);
  CHECK(duplicated[2]);
  CHECK(duplicated[4]);
  const auto repeated = values.repeated().as_series().host<bool>();
  CHECK(repeated[0]);
  CHECK_FALSE(repeated[1]);
  CHECK(repeated[3]);
}

TEST_CASE("isnat reads true for a timestamp that is missing in the validity mask", "[isnat][timeline]") {
  using pluss::table::Shelf;
  const std::vector<std::int64_t> ticks{1600000000LL * 1000000000LL, 1600000100LL * 1000000000LL, 1600000200LL * 1000000000LL};
  const Shelf events(pluss::timeline::from_epoch(ticks), pluss::make_series(std::vector<bool>{true, false, true}));
  const auto flagged = events.tl().isnat();
  const auto values = flagged.as_series().host<bool>();
  CHECK_FALSE(values[0]);
  CHECK(values[1]);
  CHECK_FALSE(values[2]);
  CHECK(flagged.nnull() == 0);
  const auto valid = events.tl().valid().as_series().host<bool>();
  CHECK(valid[0]);
  CHECK_FALSE(valid[1]);
}
