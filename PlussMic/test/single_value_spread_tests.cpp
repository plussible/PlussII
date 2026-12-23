// One value has no sample spread: the formula divides 0 by (1 - 1), which is 0/0, so the sample variance, standard
// deviation, standard error and covariance of one value are NaN. NaN is a value, so the result is present, not null.
// Dividing by the number of values instead (ddof 0) gives 0/1 = 0. A result is null only when there is no value at all,
// or fewer values than a min_count the caller asked for. These tests walk every path that computes a spread.
#include <catch2/catch_approx.hpp>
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

TEST_CASE("any and all read the cells in place and agree with a count", "[any][all]") {
  using pluss::table::Shelf;
  const auto flags = [](std::vector<bool> v) { return Shelf(pluss::make_series(v)); };
  CHECK(flags({false, false, true}).any().to_int() == 1);
  CHECK(flags({false, false, false}).any().to_int() == 0);
  CHECK(flags({true, true, true}).all().to_int() == 1);
  CHECK(flags({true, false, true}).all().to_int() == 0);
  // a missing cell is skipped: the only true cell is missing, so any is false; the only false cell is missing, so all is true
  const Shelf masked_true(pluss::make_series(std::vector<bool>{false, true}), pluss::make_series(std::vector<bool>{true, false}));
  CHECK(masked_true.any().to_int() == 0);
  const Shelf masked_false(pluss::make_series(std::vector<bool>{true, false}), pluss::make_series(std::vector<bool>{true, false}));
  CHECK(masked_false.all().to_int() == 1);
  // a slice of a longer column is read from its own first cell
  const auto tail = flags({true, true, false, false}).slice(2, 4);
  CHECK(tail.any().to_int() == 0);
  CHECK(tail.all().to_int() == 0);
  CHECK(flags({false, true, true}).slice(1, 3).all().to_int() == 1);
  CHECK(flags({true, false, true, false}).count().to_int() == 2);
}

TEST_CASE("feature reductions agree with the reduction of each feature alone", "[reduce][dataframe]") {
  using pluss::table::Axis;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const Shelf whole(pluss::make_series({1.0, 2.0, 4.0, 8.0}));
  const Shelf holes(pluss::make_series({1.0, 100.0, 4.0, 8.0}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  const DataFrame frame({{"whole", whole}, {"holes", holes}});
  const auto check = [&](const Shelf& got, double whole_value, double holes_value, bool holes_valid) {
    const auto values = got.as_series().host<double>();
    CHECK(values[0] == Catch::Approx(whole_value));
    CHECK(values[1] == Catch::Approx(holes_value));
    CHECK(got.nnull() == (holes_valid ? 0 : 1));
  };
  check(frame.sum(), 15.0, 13.0, true);
  check(frame.mean(), 3.75, 13.0 / 3.0, true);
  check(frame.min(), 1.0, 1.0, true);
  check(frame.max(), 8.0, 8.0, true);
  check(frame.var(), whole.var().to_dbl(), holes.var().to_dbl(), true);
  check(frame.std(), whole.std().to_dbl(), holes.std().to_dbl(), true);
  check(frame.prod(), 64.0, 32.0, true);
  // keeping the missing cells makes the feature that has one missing, and leaves the other alone
  const auto kept = frame.sum(Axis::Case, false).as_series().host<double>();
  CHECK(kept[0] == Catch::Approx(15.0));
  CHECK(frame.sum(Axis::Case, false).nnull() == 1);
  CHECK(frame.mean(Axis::Case, false).nnull() == 1);
}

TEST_CASE("shift, slice, filter and percentiles keep their values after the block forms", "[shift][slice][filter][percentiles]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const Shelf column(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}), pluss::make_series(std::vector<bool>{true, true, false, true, true}));
  const auto down = column.shift(2);
  const auto down_values = down.as_series().host<double>();
  CHECK(down_values[2] == 1.0);
  CHECK(down_values[4] == 3.0);
  CHECK(down.nnull() == 3);  // two vacated cells and the missing cell that moved
  const auto up = column.shift(-1);
  CHECK(up.as_series().host<double>()[0] == 2.0);
  CHECK(up.nnull() == 2);  // the missing cell that moved and the vacated cell
  CHECK(column.shift(9).nnull() == 5);

  const DataFrame frame({{"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))}, {"y", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  const auto middle = frame.slice(1, 3);
  CHECK(middle.ncases() == 2);
  CHECK(middle.features("y").as_series().host<double>()[0] == 20.0);
  const auto kept = frame.filter(Shelf(pluss::make_series(std::vector<bool>{true, false, true, false})));
  CHECK(kept.ncases() == 2);
  CHECK(kept.features("x").as_series().host<double>()[1] == 3.0);
  CHECK(kept.features("y").as_series().host<double>()[1] == 30.0);

  const Shelf values(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto points = values.percentiles({0.0, 0.5, 1.0}).as_series().host<double>();
  CHECK(points[0] == 1.0);
  CHECK(points[1] == 3.0);
  CHECK(points[2] == 5.0);
}

TEST_CASE("grouped reductions skip missing values and missing keys in place", "[group][reduce]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const Shelf key(pluss::make_series(std::vector<std::int64_t>{1, 2, 1, 2, 1, 3}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}));
  const Shelf value(pluss::make_series({1.0, 10.0, 3.0, 20.0, 100.0, 7.0}), pluss::make_series(std::vector<bool>{true, true, true, true, false, true}));
  const DataFrame frame({{"k", key}, {"v", value}});
  const auto sums = frame.group().by({"k"}).sum({"v"});
  CHECK(sums.ncases() == 2);  // the row with a missing key is left out
  const auto k = sums.features("k").as_series().host<std::int64_t>();
  const auto v = sums.features("v_sum").as_series().host<double>();
  CHECK(k[0] == 1);
  CHECK(v[0] == Catch::Approx(4.0));  // 1 + 3, the missing cell is skipped
  CHECK(v[1] == Catch::Approx(30.0));
  CHECK(frame.group().by({"k"}).mean({"v"}).features("v_mean").as_series().host<double>()[0] == Catch::Approx(2.0));
  CHECK(frame.group().by({"k"}).min({"v"}).features("v_min").as_series().host<double>()[0] == Catch::Approx(1.0));
  CHECK(frame.group().by({"k"}).max({"v"}).features("v_max").as_series().host<double>()[1] == Catch::Approx(20.0));
  CHECK(frame.group().by({"k"}).var({"v"}).features("v_var").as_series().host<double>()[1] == Catch::Approx(50.0));
  CHECK(frame.group().by({"k"}).count({"v"}).features("v_count").as_series().host<std::int64_t>()[0] == 2);
  // a group with one value has a NaN spread, and that is a value, not a missing cell
  const DataFrame single({{"k", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 2}))}, {"v", Shelf(pluss::make_series({5.0, 1.0, 3.0}))}});
  const auto spread = single.group().by({"k"}).std({"v"});
  CHECK(std::isnan(spread.features("v_std").as_series().host<double>()[0]));
  CHECK(spread.features("v_std").nnull() == 0);
}

TEST_CASE("grouping many rows in pieces gives the groups of the plain loop", "[group][pieces]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const std::int64_t n = 1 << 20;
  std::vector<std::int64_t> key(static_cast<std::size_t>(n));
  std::vector<double> value(static_cast<std::size_t>(n));
  std::vector<bool> kept(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) {
    key[static_cast<std::size_t>(i)] = (i * 7919) % 997 - 300;  // 997 groups, some negative, first seen out of order
    value[static_cast<std::size_t>(i)] = static_cast<double>(i % 13);
    kept[static_cast<std::size_t>(i)] = (i % 11) != 0;
  }
  const DataFrame frame({{"k", Shelf(pluss::make_series(key))},
                         {"v", Shelf(pluss::make_series(value), pluss::make_series(kept))}});
  const auto sums = frame.group().by({"k"}).sum({"v"});
  REQUIRE(sums.ncases() == 997);
  std::vector<double> expect(997, 0.0);
  std::vector<std::int64_t> expect_count(997, 0);
  for (std::int64_t i = 0; i < n; ++i) {
    if (kept[static_cast<std::size_t>(i)]) {
      expect[static_cast<std::size_t>(key[static_cast<std::size_t>(i)] + 300)] += value[static_cast<std::size_t>(i)];
      ++expect_count[static_cast<std::size_t>(key[static_cast<std::size_t>(i)] + 300)];
    }
  }
  const auto got_key = sums.features("k").as_series().host<std::int64_t>();
  const auto got_sum = sums.features("v_sum").as_series().host<double>();
  for (std::size_t g = 0; g < 997; ++g) {
    CHECK(got_sum[g] == Catch::Approx(expect[static_cast<std::size_t>(got_key[g] + 300)]));
  }
  // groups come in the order they first appear
  CHECK(got_key[0] == key[0]);
  CHECK(got_key[1] == key[1]);
  CHECK(got_key[2] == key[2]);
  // sorted by key on request
  const auto sorted = frame.group(pluss::table::DataFrame::GroupOptions{.sort = true}).by({"k"}).sum({"v"});
  const auto sorted_key = sorted.features("k").as_series().host<std::int64_t>();
  for (std::size_t g = 0; g < 997; ++g) CHECK(sorted_key[g] == static_cast<std::int64_t>(g) - 300);
  const auto counts = frame.group().by({"k"}).count({"v"}).features("v_count").as_series().host<std::int64_t>();
  for (std::size_t g = 0; g < 997; ++g) CHECK(counts[g] == expect_count[static_cast<std::size_t>(got_key[g] + 300)]);
}
