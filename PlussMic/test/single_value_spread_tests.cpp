// One value has no sample spread: the formula divides 0 by (1 - 1), which is 0/0, so the sample variance, standard
// deviation, standard error and covariance of one value are NaN. NaN is a value, so the result is present, not null.
// Dividing by the number of values instead (ddof 0) gives 0/1 = 0. A result is null only when there is no value at all,
// or fewer values than a min_count the caller asked for. These tests walk every path that computes a spread.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <limits>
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

TEST_CASE("distinct values, duplicates and frequencies read the cells as typed values", "[distinct][duplicates]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const double nan = std::nan("");
  const Shelf x(pluss::make_series({1.0, nan, 0.0, -0.0, 1.0, nan, 2.0, 3.0, 2.0}),
                pluss::make_series(std::vector<bool>{true, true, true, true, true, true, true, false, false}));
  // 1, NaN, 0 (and -0 the same number), 1 again, NaN again, 2, then two missing cells
  CHECK(x.ndistinct(true).shelf().as_series().host<std::int64_t>()[0] == 4);   // 1, NaN, 0, 2
  CHECK(x.ndistinct(false).shelf().as_series().host<std::int64_t>()[0] == 5);  // and the missing cells as one
  const auto first = x.distinct(false).as_series().host<double>();
  REQUIRE(first.size() == 5);
  CHECK(first[0] == 1.0);
  CHECK(std::isnan(first[1]));
  CHECK(first[2] == 0.0);
  CHECK(first[3] == 2.0);
  const auto dup = x.duplicated().as_series().host<bool>();
  const std::vector<bool> expect_dup{false, false, false, true, true, true, false, false, true};
  for (std::size_t i = 0; i < expect_dup.size(); ++i) CHECK(dup[i] == expect_dup[i]);
  const auto dup_last = x.duplicated(false, true).as_series().host<bool>();
  const std::vector<bool> expect_last{true, true, true, false, false, false, false, true, false};
  for (std::size_t i = 0; i < expect_last.size(); ++i) CHECK(dup_last[i] == expect_last[i]);
  const auto rep = x.repeated().as_series().host<bool>();
  const std::vector<bool> expect_rep{true, true, true, true, true, true, false, true, true};
  for (std::size_t i = 0; i < expect_rep.size(); ++i) CHECK(rep[i] == expect_rep[i]);
  const auto counts = x.freq().as_series().host<std::int64_t>();
  CHECK(counts.size() == 4);  // missing cells are left out by default
  // text cells: a missing cell is not the text "NULL"
  const Shelf words(pluss::make_note({"b", "a", "NULL", "b", "NULL", "c"}), pluss::make_series(std::vector<bool>{true, true, true, true, false, true}));
  CHECK(words.ndistinct(false).shelf().as_series().host<std::int64_t>()[0] == 5);
  CHECK(words.ndistinct(true).shelf().as_series().host<std::int64_t>()[0] == 4);
  // several features: rows that agree in every feature
  const DataFrame frame({{"p", Shelf(pluss::make_series({1.0, 1.0, 2.0, 1.0, 2.0}))}, {"q", Shelf(pluss::make_note({"u", "v", "u", "u", "u"}))}});
  const auto framed = frame.duplicated().as_series().host<bool>();
  const std::vector<bool> expect_frame{false, false, false, true, true};
  for (std::size_t i = 0; i < expect_frame.size(); ++i) CHECK(framed[i] == expect_frame[i]);
  CHECK(frame.drop_duplicates().ncases() == 3);
}

TEST_CASE("minimum, maximum, median and feature reductions of columns with missing cells", "[reduce][missing]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const Shelf x(pluss::make_series({4.0, 9.0, 1.0, 7.0, 100.0, 3.0}), pluss::make_series(std::vector<bool>{true, true, true, true, false, true}));
  CHECK(x.min().shelf().as_series().host<double>()[0] == 1.0);
  CHECK(x.max().shelf().as_series().host<double>()[0] == 9.0);
  CHECK(x.median().shelf().as_series().host<double>()[0] == Catch::Approx(4.0));  // 1 3 4 7 9
  const Shelf even(pluss::make_series({4.0, 9.0, 1.0, 7.0}));
  CHECK(even.median().shelf().as_series().host<double>()[0] == Catch::Approx(5.5));
  const Shelf ints(pluss::make_series(std::vector<std::int64_t>{5, 2, 8, 1}), pluss::make_series(std::vector<bool>{true, true, true, false}));
  CHECK(ints.max().shelf().as_series().host<std::int64_t>()[0] == 8);
  CHECK(ints.min().shelf().as_series().host<std::int64_t>()[0] == 2);
  const Shelf with_nan(pluss::make_series({1.0, std::nan(""), 3.0}));
  CHECK(std::isnan(with_nan.max().shelf().as_series().host<double>()[0]));
  const DataFrame frame({{"x", x}, {"y", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))}});
  const auto med = frame.median();
  CHECK(med.as_series().host<double>()[0] == Catch::Approx(4.0));
  CHECK(med.as_series().host<double>()[1] == Catch::Approx(3.5));
  CHECK(frame.sum().as_series().host<double>()[0] == Catch::Approx(24.0));
  CHECK(frame.mean().as_series().host<double>()[0] == Catch::Approx(4.8));
  CHECK(frame.var().as_series().host<double>()[0] == Catch::Approx(10.2));
  CHECK(frame.std().as_series().host<double>()[1] == Catch::Approx(1.8708286933869707));
  CHECK(frame.min().as_series().host<double>()[0] == 1.0);
  CHECK(frame.max().as_series().host<double>()[1] == 6.0);
  CHECK(frame.prod().as_series().host<double>()[1] == Catch::Approx(720.0));
}

TEST_CASE("NaN and infinity tests over a frame, one column at a time", "[nonfinite]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const double nan = std::nan(""), inf = std::numeric_limits<double>::infinity();
  const DataFrame frame({{"a", Shelf(pluss::make_series({1.0, nan, 3.0, inf}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
                         {"b", Shelf(pluss::make_series({nan, 2.0, 3.0, 4.0}))}});
  const auto isnan = frame.isnan();
  const auto a = isnan.features("a").as_series().host<bool>();
  const auto b = isnan.features("b").as_series().host<bool>();
  CHECK(!a[0]); CHECK(a[1]); CHECK(!a[2]); CHECK(!a[3]);
  CHECK(b[0]); CHECK(!b[1]);
  CHECK(frame.dropnan().ncases() == 2);          // rows 2 and 3 have no NaN
  CHECK(frame.dropnan({}, true).ncases() == 4);  // no row is NaN in every feature
  CHECK(frame.dropinf().ncases() == 3);
  const auto filled = frame.fillnan(-1.0);
  CHECK(filled.features("b").as_series().host<double>()[0] == -1.0);
  CHECK(filled.features("a").as_series().host<double>()[1] == -1.0);
  CHECK(frame.notnan().features("b").as_series().host<bool>()[0] == false);
}

TEST_CASE("text operations over many cells give the same cells as one at a time", "[text][pieces]") {
  using pluss::table::Shelf;
  std::vector<std::string> cells;
  for (int i = 0; i < 20000; ++i) cells.push_back("  Item-" + std::to_string(i) + " Alpha_" + std::to_string(i % 7) + "  ");
  const Shelf text(pluss::make_note(cells));
  const auto lower = text.lower();
  const auto upper = text.upper();
  const auto stripped = text.strip();
  const auto found = text.matches("Item-1[0-9]*");
  const auto counted = text.nt().count("[0-9]+");
  const auto replaced = text.nt().replace("[0-9]+", "#", pluss::table::TextOptions{true, true});
  for (int i = 0; i < 20000; i += 997) {
    const auto& s = cells[static_cast<std::size_t>(i)];
    std::string lo = s, up = s;
    for (auto& c : lo) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (auto& c : up) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    CHECK(std::string(lower.as_note().at(i)) == lo);
    CHECK(std::string(upper.as_note().at(i)) == up);
    CHECK(std::string(stripped.as_note().at(i)) == s.substr(2, s.size() - 4));
    CHECK(std::string(replaced.as_note().at(i)) == "  Item-# Alpha_#  ");
  }
  const auto flags = found.as_series().host<bool>();
  CHECK(flags[1] == true);    // "Item-1" followed by no further digit
  CHECK(counted.as_series().host<std::int64_t>()[12345] == 2);
}

TEST_CASE("characters of a text cell are counted as characters, not bytes", "[text][chars]") {
  using pluss::table::Shelf;
  const Shelf text(pluss::make_note({"caf\xC3\xA9 au lait", "abc", "", "\xE2\x82\xAC" "uro", "x"}));
  const auto tail = text.chars(-3);
  CHECK(std::string(tail.as_note().at(0)) == "ait");
  CHECK(std::string(tail.as_note().at(1)) == "abc");
  CHECK(std::string(tail.as_note().at(2)) == "");
  CHECK(std::string(tail.as_note().at(3)) == "uro");
  CHECK(std::string(tail.as_note().at(4)) == "x");
  const auto window = text.chars(2, 5);
  CHECK(std::string(window.as_note().at(0)) == "f\xC3\xA9 ");
  CHECK(std::string(window.as_note().at(3)) == "ro");
  const auto stepped = text.chars(0, std::nullopt, 2);
  CHECK(std::string(stepped.as_note().at(0)) == "cf uli");
  CHECK(std::string(stepped.as_note().at(3)) == "\xE2\x82\xAC" "r");
  const auto reversed = text.chars(-1, std::nullopt, -1);
  CHECK(std::string(reversed.as_note().at(1)) == "cba");
  CHECK(std::string(reversed.as_note().at(3)) == "oru\xE2\x82\xAC");
  // many cells: the same answer as one at a time
  std::vector<std::string> cells;
  for (int i = 0; i < 20000; ++i) cells.push_back("item-" + std::to_string(i) + " alpha");
  const Shelf many(pluss::make_note(cells));
  const auto cut = many.chars(1, 4);
  for (int i = 0; i < 20000; i += 997) CHECK(std::string(cut.as_note().at(i)) == cells[static_cast<std::size_t>(i)].substr(1, 3));
}

TEST_CASE("top, bottom, case of the extreme, and difference read the cells in place", "[top][extreme][diff]") {
  using pluss::table::Shelf;
  const Shelf x(pluss::make_series({5.0, 9.0, 1.0, 9.0, 7.0, 3.0, 8.0}), pluss::make_series(std::vector<bool>{true, true, true, true, false, true, true}));
  const auto top3 = x.top(3).as_series().host<double>();
  CHECK(top3 == std::vector<double>{9.0, 9.0, 8.0});
  const auto bottom2 = x.bottom(2).as_series().host<double>();
  CHECK(bottom2 == std::vector<double>{1.0, 3.0});
  const pluss::table::Shelf all = x.top(7);  // six observed cells, then the missing one
  CHECK(all.size() == 7);
  CHECK(all.as_series().host<double>()[5] == 1.0);
  CHECK(all.nnull() == 1);
  // ties keep their order: the first 9 comes first
  const auto order = pluss::table::Shelf(x).arrange(false, true).as_series().host<double>();
  CHECK(order[0] == 9.0);
  CHECK(x.csmax().shelf().size() == 1);
  CHECK(x.csmin().shelf().size() == 1);
  const Shelf y(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}), pluss::make_series(std::vector<bool>{true, true, false, true, true}));
  const auto d = y.ts().diff();
  const auto dv = d.as_series().host<double>();
  CHECK(std::isnan(dv[0]));
  CHECK(dv[1] == 3.0);
  CHECK(std::isnan(dv[2]));   // uses the missing cell
  CHECK(std::isnan(dv[3]));
  CHECK(dv[4] == 9.0);
  CHECK(d.nnull() == 3);
  const auto d2 = y.ts().diff(2).as_series().host<double>();
  CHECK(std::isnan(d2[0]));
  CHECK(std::isnan(d2[1]));
  CHECK(std::isnan(d2[2]));
  CHECK(d2[3] == 12.0);
  CHECK(std::isnan(d2[4]));   // uses the missing cell
}

TEST_CASE("a missing key kept as a group of its own, distinct counts per group, and transform", "[group][nullkey][transform]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  // keys: 3, missing, 1, 3, missing, 2, 1 -> groups in order of first appearance: 3, missing, 1, 2
  const std::vector<std::int64_t> key{3, 0, 1, 3, 0, 2, 1};
  const std::vector<bool> key_ok{true, false, true, true, false, true, true};
  const std::vector<double> value{10, 20, 30, 40, 50, 60, 70};
  const std::vector<std::int64_t> label{5, 5, 6, 5, 7, 6, 7};
  const DataFrame frame({{"k", Shelf(pluss::make_series(key), pluss::make_series(key_ok))},
                         {"v", Shelf(pluss::make_series(value))},
                         {"w", Shelf(pluss::make_series(label))}});
  const auto kept = frame.group(DataFrame::GroupOptions{.dropnull = false}).by({"k"}).sum({"v"});
  REQUIRE(kept.ncases() == 4);
  const auto sums = kept.features("v_sum").as_series().host<double>();
  CHECK(sums == std::vector<double>{50.0, 70.0, 100.0, 60.0});
  const auto keys = kept.features("k");
  CHECK(!pluss::table::detail::valid_at(keys, 1));
  CHECK(pluss::table::detail::valid_at(keys, 0));
  const auto dropped = frame.group().by({"k"}).sum({"v"});
  CHECK(dropped.ncases() == 3);
  // the missing group first, as it first appears at row 0
  const std::vector<std::int64_t> key0{0, 4, 4, 0, 9};
  const std::vector<bool> ok0{false, true, true, false, true};
  const DataFrame lead({{"k", Shelf(pluss::make_series(key0), pluss::make_series(ok0))}, {"v", Shelf(pluss::make_series(std::vector<double>{1, 2, 3, 4, 5}))}});
  const auto lead_sums = lead.group(DataFrame::GroupOptions{.dropnull = false}).by({"k"}).sum({"v"}).features("v_sum").as_series().host<double>();
  CHECK(lead_sums == std::vector<double>{5.0, 5.0, 5.0});
  // distinct values of w in each group (keys 3, 1, 2 only: missing keys dropped)
  const auto nd = frame.group().by({"k"}).ndistinct({"w"}).features("w_ndistinct").as_series().host<std::int64_t>();
  CHECK(nd == std::vector<std::int64_t>{1, 2, 1});  // keys 3, 1, 2
  // transform: every row gets the sum of its group
  const auto tr = frame.group(DataFrame::GroupOptions{.dropnull = false}).by({"k"}).transform({{.feature = "v", .op = DataFrame::GroupOp::Sum}});
  CHECK(tr.features("v_sum").as_series().host<double>() == std::vector<double>{50.0, 70.0, 100.0, 50.0, 70.0, 60.0, 100.0});
}

TEST_CASE("Kendall tau by sorting gives the tau of the pair count", "[corr][kendall]") {
  using pluss::table::Shelf;
  using pluss::table::ShelfCorrMethod;
  // a small set with ties in both columns, checked against the count over all pairs
  const std::vector<double> a{1, 2, 2, 3, 5, 5, 5, 8, 9, 9, 4, 7};
  const std::vector<double> b{3, 1, 1, 4, 4, 2, 6, 6, 7, 8, 5, 5};
  std::int64_t c = 0, d = 0, tx = 0, ty = 0, txy = 0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    for (std::size_t j = i + 1; j < a.size(); ++j) {
      const double dx = a[i] - a[j], dy = b[i] - b[j];
      if (dx == 0 && dy == 0) ++txy;
      else if (dx == 0) ++tx;
      else if (dy == 0) ++ty;
      else if (dx * dy > 0) ++c;
      else ++d;
    }
  }
  const double n0 = static_cast<double>(c + d + tx + ty + txy);
  const double expect = static_cast<double>(c - d) / std::sqrt((n0 - static_cast<double>(tx + txy)) * (n0 - static_cast<double>(ty + txy)));
  const Shelf left(pluss::make_series(a)), right(pluss::make_series(b));
  CHECK(left.corr(right, ShelfCorrMethod::KendallTau) == Catch::Approx(expect).epsilon(1e-12));
  // many cells: perfect order, reversed order
  std::vector<double> up(5000), down(5000);
  for (int i = 0; i < 5000; ++i) { up[i] = i; down[i] = 5000 - i; }
  const Shelf u(pluss::make_series(up)), dn(pluss::make_series(down));
  CHECK(u.corr(u, ShelfCorrMethod::KendallTau) == Catch::Approx(1.0));
  CHECK(u.corr(dn, ShelfCorrMethod::KendallTau) == Catch::Approx(-1.0));
}

TEST_CASE("forward and backward fill move cells in place, with and without a limit", "[fill][missing]") {
  using pluss::table::Shelf;
  const std::vector<double> v{1, 2, 3, 4, 5, 6, 7, 8};
  const std::vector<bool> ok{false, true, false, false, false, true, false, false};
  const Shelf s(pluss::make_series(v), pluss::make_series(ok));
  const auto f = s.ffill();
  CHECK(f.as_series().host<double>()[2] == 2.0);
  CHECK(f.as_series().host<double>()[4] == 2.0);
  CHECK(f.as_series().host<double>()[7] == 6.0);
  CHECK(pluss::table::detail::valid_at(f, 1));
  CHECK(!pluss::table::detail::valid_at(f, 0));  // nothing before it to take from
  const auto f1 = s.ffill(1);
  CHECK(pluss::table::detail::valid_at(f1, 2));
  CHECK(!pluss::table::detail::valid_at(f1, 3));
  CHECK(pluss::table::detail::valid_at(f1, 6));
  CHECK(!pluss::table::detail::valid_at(f1, 7));
  const auto b = s.bfill();
  CHECK(b.as_series().host<double>()[0] == 2.0);
  CHECK(b.as_series().host<double>()[4] == 6.0);
  CHECK(!pluss::table::detail::valid_at(b, 7));  // nothing after it to take from
  const auto b2 = s.bfill(2);
  CHECK(!pluss::table::detail::valid_at(b2, 2));  // three cells before the next observed: only two are filled
  CHECK(pluss::table::detail::valid_at(b2, 3));
  CHECK(pluss::table::detail::valid_at(b2, 4));
  CHECK(b2.as_series().host<double>()[3] == 6.0);
}

TEST_CASE("any and all of a table of flags scan each feature where it is", "[any][all]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const DataFrame frame({{"p", Shelf(pluss::make_series(std::vector<bool>{true, true, true}))},
                         {"q", Shelf(pluss::make_series(std::vector<bool>{false, false, false}))},
                         {"r", Shelf(pluss::make_series(std::vector<bool>{true, false, true}), pluss::make_series(std::vector<bool>{true, true, false}))},
                         {"s", Shelf(pluss::make_series(std::vector<bool>{false, false, true}), pluss::make_series(std::vector<bool>{true, true, false}))}});
  const auto any = frame.any();
  CHECK(any.as_series().host<bool>() == std::vector<bool>{true, false, true, false});
  const auto all = frame.all();
  CHECK(all.as_series().host<bool>() == std::vector<bool>{true, false, false, false});
  // missing cells are skipped by default; kept they leave the answer missing
  const auto strict = frame.any(false);
  CHECK(pluss::table::detail::valid_at(strict, 0));
  CHECK(!pluss::table::detail::valid_at(strict, 2));
  CHECK(!pluss::table::detail::valid_at(frame.all(false), 3));
}

TEST_CASE("percentiles and describe select the order statistics they need", "[percentiles][describe]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  std::vector<double> v;
  std::vector<bool> ok;
  for (int i = 0; i < 1001; ++i) {
    v.push_back(static_cast<double>((i * 37) % 1001));
    ok.push_back(i % 10 != 3);
  }
  const Shelf s(pluss::make_series(v), pluss::make_series(ok));
  std::vector<double> seen;
  for (std::size_t i = 0; i < v.size(); ++i) if (ok[i]) seen.push_back(v[i]);
  std::sort(seen.begin(), seen.end());
  const auto at = [&](double p) {
    const double pos = p * static_cast<double>(seen.size() - 1);
    const auto lo = static_cast<std::size_t>(std::floor(pos));
    const auto hi = static_cast<std::size_t>(std::ceil(pos));
    return seen[lo] * (1.0 - (pos - std::floor(pos))) + seen[hi] * (pos - std::floor(pos));
  };
  const auto got = s.percentiles({0.0, 0.1, 0.25, 0.5, 0.9, 1.0}).as_series().host<double>();
  const std::vector<double> points{0.0, 0.1, 0.25, 0.5, 0.9, 1.0};
  for (std::size_t k = 0; k < points.size(); ++k) CHECK(got[k] == Catch::Approx(at(points[k])));
  // many points: the whole column is ordered
  std::vector<double> many;
  for (int k = 0; k <= 40; ++k) many.push_back(k / 40.0);
  const auto got_many = s.percentiles(pluss::msharp::RangeView::Double(std::span<const double>(many))).as_series().host<double>();
  for (std::size_t k = 0; k < many.size(); ++k) CHECK(got_many[k] == Catch::Approx(at(many[k])));
  const DataFrame frame({{"x", s}, {"y", Shelf(pluss::make_series(std::vector<std::int64_t>(1001, 7)))}});
  const auto d = frame.describe();
  const auto x = d.features("x").as_series().host<double>();
  CHECK(x[0] == static_cast<double>(seen.size()));
  CHECK(x[3] == seen.front());
  CHECK(x[4] == Catch::Approx(at(0.25)));
  CHECK(x[5] == Catch::Approx(at(0.5)));
  CHECK(x[6] == Catch::Approx(at(0.75)));
  CHECK(x[7] == seen.back());
  double sum = 0.0;
  for (const double value : seen) sum += value;
  const double mean = sum / static_cast<double>(seen.size());
  double spread = 0.0;
  for (const double value : seen) spread += (value - mean) * (value - mean);
  CHECK(x[1] == Catch::Approx(mean));
  CHECK(x[2] == Catch::Approx(std::sqrt(spread / static_cast<double>(seen.size() - 1))));
  const auto y = d.features("y").as_series().host<double>();
  CHECK(y[0] == 1001.0);
  CHECK(y[1] == 7.0);
  CHECK(y[2] == 0.0);
  CHECK(y[5] == 7.0);
}

TEST_CASE("top and bottom of a table pick the rows of the extreme cells", "[top][bottom][frame]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const DataFrame frame({{"a", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4, 5, 6}))},
                         {"b", Shelf(pluss::make_series(std::vector<double>{5.0, 9.0, 1.0, 9.0, 7.0, 3.0}))}});
  const auto top = frame.top("b", 3);
  CHECK(top.features("b").as_series().host<double>() == std::vector<double>{9.0, 9.0, 7.0});
  CHECK(top.features("a").as_series().host<std::int64_t>() == std::vector<std::int64_t>{2, 4, 5});  // the tie keeps its order
  const auto bottom = frame.bottom("b", 2);
  CHECK(bottom.features("a").as_series().host<std::int64_t>() == std::vector<std::int64_t>{3, 6});
  CHECK(frame.top("b", 100).ncases() == 6);
  CHECK(frame.top("b", 0).ncases() == 0);
  CHECK_THROWS_AS(frame.top("missing", 2), pluss::Error);
}

TEST_CASE("take, drops, counts and extreme cases read the cells where they are", "[take][drop][count][csmin]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const std::vector<double> v{3.0, nan, 1.0, inf, 5.0, -inf, 2.0};
  const std::vector<bool> ok{true, true, true, true, false, true, true};
  const Shelf s(pluss::make_series(v), pluss::make_series(ok));
  // take with negative and repeated positions, values and mask together
  const std::vector<std::int64_t> at{-1, 0, 4, 0, -3};
  const auto t = s.take(at);
  const auto tv = t.as_series().host<double>();
  CHECK(tv[0] == 2.0);
  CHECK(tv[1] == 3.0);
  CHECK(tv[3] == 3.0);
  CHECK(tv[4] == 5.0);
  CHECK(pluss::table::detail::valid_at(t, 1));
  CHECK(!pluss::table::detail::valid_at(t, 2));
  CHECK(pluss::table::detail::valid_at(t, 4) == false);
  const std::vector<std::int64_t> bad{7};
  CHECK_THROWS_AS(s.take(bad), pluss::Error);
  // drops: a missing cell is not a NaN, and a NaN is not infinite
  CHECK(s.dropnull().size() == 6);
  CHECK(s.dropnan().size() == 6);                   // only the NaN goes (the missing cell stays)
  CHECK(s.dropinf().size() == 5);                   // +inf and -inf go
  CHECK(s.dropposinf().size() == 6);
  CHECK(s.dropneginf().size() == 6);
  CHECK(s.dropinvalid().size() == 3);  // 3, 1 and 2 stay
  const Shelf clean(pluss::make_series(std::vector<double>{1.0, 2.0}));
  CHECK(clean.dropnan().size() == 2);
  // counts
  CHECK(s.count().as_series().host<std::int64_t>().front() == 6);
  const Shelf flags(pluss::make_series(std::vector<bool>{true, false, true, true}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  CHECK(flags.count(true).as_series().host<std::int64_t>().front() == 2);
  CHECK(flags.count(false).as_series().host<std::int64_t>().front() == 1);
  // extreme cases down a table
  const DataFrame frame({{"x", Shelf(pluss::make_series(std::vector<double>{4.0, 1.0, 9.0, 1.0}))},
                         {"y", Shelf(pluss::make_series(std::vector<std::int64_t>{7, 7, 2, 8}), pluss::make_series(std::vector<bool>{true, true, false, true}))}});
  const auto lo = frame.csmin();
  CHECK(pluss::table::detail::valid_at(lo, 0));
  const auto hi = frame.csmax();
  CHECK(hi.size() == 2);
  const auto cnt = frame.count();
  CHECK(cnt.as_series().host<std::int64_t>() == std::vector<std::int64_t>{4, 3});
}

TEST_CASE("correlation and covariance read the pairs of cells where they are", "[corr][covar]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  using pluss::table::ShelfCorrMethod;
  const std::int64_t n = 5000;
  std::vector<double> x(static_cast<std::size_t>(n)), y(static_cast<std::size_t>(n)), z(static_cast<std::size_t>(n));
  std::vector<bool> xok(static_cast<std::size_t>(n)), yok(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) {
    const auto u = static_cast<std::size_t>(i);
    x[u] = std::sin(0.01 * static_cast<double>(i)) * 10.0 + static_cast<double>(i % 7);
    y[u] = 0.5 * x[u] + std::cos(0.02 * static_cast<double>(i)) * 3.0;
    z[u] = static_cast<double>((i * 37) % 101);
    xok[u] = (i % 13) != 4;
    yok[u] = (i % 17) != 6;
  }
  y[100] = std::numeric_limits<double>::quiet_NaN();
  // the reference: the pairs that are observed in both columns, the two-pass formula
  const auto reference = [&](const std::vector<double>& p, const std::vector<bool>* pok, const std::vector<double>& q, const std::vector<bool>* qok, bool finite_only) {
    double n_pairs = 0.0, mp = 0.0, mq = 0.0;
    for (std::size_t i = 0; i < p.size(); ++i) {
      if ((pok && !(*pok)[i]) || (qok && !(*qok)[i])) continue;
      if (finite_only && !(std::isfinite(p[i]) && std::isfinite(q[i]))) continue;
      n_pairs += 1.0; mp += p[i]; mq += q[i];
    }
    mp /= n_pairs; mq /= n_pairs;
    double sxx = 0.0, syy = 0.0, sxy = 0.0;
    for (std::size_t i = 0; i < p.size(); ++i) {
      if ((pok && !(*pok)[i]) || (qok && !(*qok)[i])) continue;
      if (finite_only && !(std::isfinite(p[i]) && std::isfinite(q[i]))) continue;
      sxx += (p[i] - mp) * (p[i] - mp); syy += (q[i] - mq) * (q[i] - mq); sxy += (p[i] - mp) * (q[i] - mq);
    }
    return std::array<double, 4>{n_pairs, sxx, syy, sxy};
  };
  const Shelf sx(pluss::make_series(x), pluss::make_series(xok));
  const Shelf sy(pluss::make_series(y), pluss::make_series(yok));
  const auto r = reference(x, &xok, y, &yok, true);
  CHECK(sx.corr(sy, ShelfCorrMethod::Pearson) == Catch::Approx(r[3] / std::sqrt(r[1] * r[2])).epsilon(1e-10));
  // covariance counts the NaN pair too, so it is NaN; without the NaN cell it is the reference
  CHECK(std::isnan(sx.covar(sy).as_series().host<double>().front()));
  y[100] = 1.0;
  const Shelf sy2(pluss::make_series(y), pluss::make_series(yok));
  const auto r2 = reference(x, &xok, y, &yok, false);
  pluss::table::StatisticOptions options;
  options.ddof = 1;
  CHECK(sx.covar(sy2, options).as_series().host<double>().front() == Catch::Approx(r2[3] / (r2[0] - 1.0)).epsilon(1e-10));
  options.ddof = 0;
  CHECK(sx.covar(sy2, options).as_series().host<double>().front() == Catch::Approx(r2[3] / r2[0]).epsilon(1e-10));
  const auto cw = sx.corr_with(sy2);
  CHECK(cw.as_series().host<double>().front() == Catch::Approx(r2[3] / std::sqrt(r2[1] * r2[2])).epsilon(1e-10));
  CHECK(!sx.corr_with(sy2, ShelfCorrMethod::Pearson, 100000).shelf().as_series().host<double>().empty());
  // a table: the matrix of covariances and of correlations
  const DataFrame frame({{"x", sx}, {"y", sy2}, {"z", Shelf(pluss::make_series(z))}});
  const auto cov = frame.covar(options);
  CHECK(cov.features("x").as_series().host<double>()[1] == Catch::Approx(r2[3] / r2[0]).epsilon(1e-10));
  CHECK(cov.features("y").as_series().host<double>()[0] == Catch::Approx(r2[3] / r2[0]).epsilon(1e-10));
  const auto rz = reference(x, &xok, z, nullptr, false);
  CHECK(cov.features("z").as_series().host<double>()[0] == Catch::Approx(rz[3] / rz[0]).epsilon(1e-10));
  const auto cor = frame.corr();
  CHECK(cor.features("x").as_series().host<double>()[0] == Catch::Approx(1.0));
  CHECK(cor.features("z").as_series().host<double>()[1] == Catch::Approx(reference(y, &yok, z, nullptr, true)[3] / std::sqrt(reference(y, &yok, z, nullptr, true)[1] * reference(y, &yok, z, nullptr, true)[2])).epsilon(1e-10));
}

TEST_CASE("an adjusted exponential mean is the weighted mean of the observed cells", "[ewm]") {
  using pluss::table::Shelf;
  const std::vector<double> v{1.0, 4.0, 2.0, 8.0, 5.0, 7.0, 3.0};
  const std::vector<bool> ok{false, true, true, false, true, true, true};
  const Shelf s(pluss::make_series(v), pluss::make_series(ok));
  const double alpha = 0.3, beta = 0.7;
  for (const bool ignore : {false, true}) {
    const auto out = s.ts().ewm(alpha, pluss::table::WindowStatistic::Mean, true, false, 1, ignore);
    const auto got = out.as_series().host<double>();
    std::int64_t seen = 0;
    for (std::size_t t = 0; t < v.size(); ++t) {
      double num = 0.0, den = 0.0;
      std::int64_t rank = 0;
      for (std::size_t j = 0; j <= t; ++j) {
        if (!ok[j]) continue;
        ++rank;
      }
      std::int64_t before = rank;
      for (std::size_t j = 0; j <= t; ++j) {
        if (!ok[j]) continue;
        std::int64_t age = ignore ? before - 1 : static_cast<std::int64_t>(t - j);
        if (ignore) --before;
        const double w = std::pow(beta, static_cast<double>(age));
        num += w * v[j];
        den += w;
      }
      if (ok[t]) ++seen;
      if (den > 0.0) CHECK(got[t] == Catch::Approx(num / den).epsilon(1e-12));
      CHECK(pluss::table::detail::valid_at(out, static_cast<std::int64_t>(t)) == (seen >= 1));
    }
  }
}

TEST_CASE("mode, rank, rolling sums, dropnull, grouped transform and matmul keep their values", "[mode][rank][rolling][dropnull][transform][matmul]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  // mode: ties come out in ascending order, -0 counts with 0, a missing cell is not a value
  const Shelf m(pluss::make_series(std::vector<double>{3.0, 1.0, 3.0, 1.0, -0.0, 0.0, 0.0, 9.0}),
                pluss::make_series(std::vector<bool>{true, true, true, true, true, true, true, false}));
  const auto modes = m.mode().as_series().host<double>();
  REQUIRE(modes.size() == 1);
  CHECK(modes[0] == 0.0);
  const Shelf tied(pluss::make_series(std::vector<std::int64_t>{5, 2, 5, 2, 7}));
  const auto tm = tied.mode().as_series().host<double>();
  REQUIRE(tm.size() == 2);
  CHECK(tm[0] == 2.0);
  CHECK(tm[1] == 5.0);
  // rank with every tie rule
  const Shelf r(pluss::make_series(std::vector<double>{10.0, 20.0, 10.0, 30.0, 20.0}));
  CHECK(r.rank(pluss::table::RankTieRule::Lowest).as_series().host<double>() == std::vector<double>{1, 3, 1, 5, 3});
  CHECK(r.rank(pluss::table::RankTieRule::Highest).as_series().host<double>() == std::vector<double>{2, 4, 2, 5, 4});
  CHECK(r.rank(pluss::table::RankTieRule::First).as_series().host<double>() == std::vector<double>{1, 3, 2, 5, 4});
  CHECK(r.rank(pluss::table::RankTieRule::Dense).as_series().host<double>() == std::vector<double>{1, 2, 1, 3, 2});
  CHECK(r.rank(pluss::table::RankTieRule::Average).as_series().host<double>() == std::vector<double>{1.5, 3.5, 1.5, 5, 3.5});
  // rolling sum and mean with a missing cell
  const Shelf w(pluss::make_series(std::vector<double>{1, 2, 3, 4, 5, 6}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}));
  const auto rs = w.ts().rolling(3, pluss::table::WindowStatistic::Sum, pluss::table::WindowOptions{.min_count = 2});
  const auto rv = rs.as_series().host<double>();
  CHECK(rv[1] == 3.0);
  CHECK(rv[2] == 3.0);   // 1 + 2, the missing cell adds nothing
  CHECK(rv[3] == 6.0);   // 2 + 4
  CHECK(rv[5] == 15.0);
  CHECK(!pluss::table::detail::valid_at(rs, 0));
  const auto rm = w.ts().rolling(3, pluss::table::WindowStatistic::Mean, pluss::table::WindowOptions{.min_count = 2}).as_series().host<double>();
  CHECK(rm[3] == 3.0);
  // dropnull over cases: all, any, threshold
  const DataFrame f({{"a", Shelf(pluss::make_series(std::vector<double>{1, 2, 3, 4}), pluss::make_series(std::vector<bool>{true, false, false, true}))},
                     {"b", Shelf(pluss::make_series(std::vector<double>{1, 2, 3, 4}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
                     {"c", Shelf(pluss::make_series(std::vector<double>{1, 2, 3, 4}))}});
  DataFrame::DropOptions any_opts;
  CHECK(f.dropnull(any_opts).ncases() == 2);
  DataFrame::DropOptions all_opts;
  all_opts.all = true;
  CHECK(f.dropnull(all_opts).ncases() == 4);  // the unmasked feature c is observed in every case
  DataFrame::DropOptions three;
  three.threshold = 3;
  CHECK(f.dropnull(three).ncases() == 2);  // rows 0 and 3 have three observed cells
  // grouped transform: a missing group value gives a missing row, the others broadcast
  const Shelf keys = Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 1, 2, 3})).name("k");
  const Shelf vals = Shelf(pluss::make_series(std::vector<double>{1, 10, 3, 20, 5})).name("v");
  const auto means = vals.group().by(keys).transform(pluss::table::GroupOp::Mean).as_series().host<double>();
  CHECK(means == std::vector<double>{2, 15, 2, 15, 5});
  // matmul of two columns, long enough to run in pieces
  std::vector<double> big(3000000, 0.5);
  const Shelf bs(pluss::make_series(big));
  CHECK(bs.matmul(bs).as_series().host<double>().front() == Catch::Approx(750000.0).epsilon(1e-12));
}

TEST_CASE("counts of NaN and infinite cells, and frames with equal case labels", "[nnan][match]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const Shelf s(pluss::make_series(std::vector<double>{1.0, nan, inf, -inf, nan, -inf, inf, inf}),
                pluss::make_series(std::vector<bool>{true, true, true, true, false, true, true, false}));
  CHECK(s.nnan() == 1);     // the NaN under a missing cell is not counted
  CHECK(s.nposinf() == 2);  // the +inf at the last position is missing
  CHECK(s.nneginf() == 2);
  const Shelf plain(pluss::make_series(std::vector<float>{1.0f, std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity()}));
  CHECK(plain.nposinf() == 1);
  CHECK(plain.nneginf() == 1);
  CHECK(plain.nnan() == 0);
  // two frames built apart with the same case labels pair their cases in order
  const DataFrame left({{"a", Shelf(pluss::make_series(std::vector<double>{1, 2, 3, 4, 5}))}, {"b", Shelf(pluss::make_series(std::vector<double>{2, 4, 6, 8, 11}))}});
  const DataFrame right({{"a", Shelf(pluss::make_series(std::vector<double>{5, 4, 3, 2, 1}))}, {"b", Shelf(pluss::make_series(std::vector<double>{1, 3, 2, 5, 4}))}});
  const auto cw = left.corr_with(right).as_series().host<double>();
  REQUIRE(cw.size() == 2);
  CHECK(cw[0] == Catch::Approx(-1.0));
}

TEST_CASE("rolling and expanding extremes match a pass over each window", "[rolling][expanding]") {
  using pluss::table::Shelf;
  using pluss::table::WindowStatistic;
  std::vector<double> v;
  std::vector<bool> ok;
  for (int i = 0; i < 400; ++i) {
    v.push_back(std::sin(i * 0.37) * 50.0 + (i % 11));
    ok.push_back(i % 9 != 4);
  }
  const Shelf s(pluss::make_series(v), pluss::make_series(ok));
  for (const auto stat : {WindowStatistic::Minimum, WindowStatistic::Maximum}) {
    const bool want_min = stat == WindowStatistic::Minimum;
    for (const std::int64_t window : {1, 3, 10, 57}) {
      const auto out = s.ts().rolling(window, stat, pluss::table::WindowOptions{.min_count = 2});
      const auto got = out.as_series().host<double>();
      for (std::int64_t i = 0; i < 400; ++i) {
        double best = want_min ? 1e300 : -1e300;
        int seen = 0;
        for (std::int64_t j = std::max<std::int64_t>(0, i - window + 1); j <= i; ++j) {
          if (!ok[static_cast<std::size_t>(j)]) continue;
          ++seen;
          best = want_min ? std::min(best, v[static_cast<std::size_t>(j)]) : std::max(best, v[static_cast<std::size_t>(j)]);
        }
        CHECK(pluss::table::detail::valid_at(out, i) == (seen >= 2));
        if (seen >= 2) CHECK(got[static_cast<std::size_t>(i)] == best);
      }
    }
    const auto grown = s.ts().expanding(stat).as_series().host<double>();
    double best = want_min ? 1e300 : -1e300;
    for (std::size_t i = 0; i < 400; ++i) {
      if (ok[i]) best = want_min ? std::min(best, v[i]) : std::max(best, v[i]);
      if (i > 4) CHECK(grown[i] == best);
    }
  }
}

TEST_CASE("rolling and expanding sums and spreads match a direct pass over each window", "[rolling][expanding]") {
  using pluss::table::Shelf;
  using pluss::table::WindowStatistic;
  std::vector<double> v;
  std::vector<bool> ok;
  for (int i = 0; i < 600; ++i) {
    v.push_back(1.0e7 + std::sin(i * 0.61) * 3.0 + (i % 7) * 0.25);
    ok.push_back(i % 13 != 5);
  }
  const Shelf s(pluss::make_series(v), pluss::make_series(ok));
  for (const std::int64_t window : {2, 10, 41}) {
    const auto sum = s.ts().rolling(window, WindowStatistic::Sum, pluss::table::WindowOptions{.min_count = 3});
    const auto mean = s.ts().rolling(window, WindowStatistic::Mean, pluss::table::WindowOptions{.min_count = 3});
    const auto var = s.ts().rolling(window, WindowStatistic::Var, pluss::table::WindowOptions{.min_count = 3});
    const auto sd = s.ts().rolling(window, WindowStatistic::Std, pluss::table::WindowOptions{.min_count = 3});
    const auto gs = sum.as_series().host<double>(), gm = mean.as_series().host<double>(), gv = var.as_series().host<double>(),
               gd = sd.as_series().host<double>();
    for (std::int64_t i = 0; i < 600; ++i) {
      std::vector<double> in;
      for (std::int64_t j = std::max<std::int64_t>(0, i - window + 1); j <= i; ++j)
        if (ok[static_cast<std::size_t>(j)]) in.push_back(v[static_cast<std::size_t>(j)]);
      const bool defined = in.size() >= 3;
      CHECK(pluss::table::detail::valid_at(sum, i) == defined);
      CHECK(pluss::table::detail::valid_at(var, i) == defined);
      if (!defined) continue;
      long double t = 0;
      for (double x : in) t += x;
      const long double m = t / in.size();
      long double q = 0;
      for (double x : in) q += (x - m) * (x - m);
      const double want_var = static_cast<double>(q / (in.size() - 1));
      const auto k = static_cast<std::size_t>(i);
      CHECK(std::abs(gs[k] - static_cast<double>(t)) <= 1e-9 * std::abs(static_cast<double>(t)));
      CHECK(std::abs(gm[k] - static_cast<double>(m)) <= 1e-9 * std::abs(static_cast<double>(m)));
      CHECK(std::abs(gv[k] - want_var) <= 1e-6 * want_var + 1e-9);
      CHECK(std::abs(gd[k] - std::sqrt(want_var)) <= 1e-6 * std::sqrt(want_var) + 1e-9);
    }
  }
}

TEST_CASE("lag, lead, returns and log returns follow the shifted cell, one pass", "[shift][returns]") {
  using pluss::table::Shelf;
  std::vector<double> v;
  std::vector<bool> ok;
  for (int i = 0; i < 120; ++i) {
    v.push_back(i == 30 ? 0.0 : i == 50 ? -2.0 : i == 70 ? std::numeric_limits<double>::quiet_NaN() : 1.0 + (i % 17) * 0.5);
    ok.push_back(i % 23 != 9);
  }
  const Shelf s(pluss::make_series(v), pluss::make_series(ok));
  for (const std::int64_t p : {1, 5, -1, -4}) {
    const auto lag = s.ts().lag(p), lead = s.ts().lead(p), ret = s.ts().returns(p), lg = s.ts().log_returns(p);
    const auto vl = lag.as_series().host<double>(), vd = lead.as_series().host<double>(), vr = ret.as_series().host<double>(),
               vg = lg.as_series().host<double>();
    for (std::int64_t i = 0; i < 120; ++i) {
      const auto at = [&](std::int64_t k) { return k >= 0 && k < 120 && ok[static_cast<std::size_t>(k)]; };
      const auto val = [&](std::int64_t k) { return v[static_cast<std::size_t>(k)]; };
      const auto k = static_cast<std::size_t>(i);
      const bool have = at(i) && at(i - p);
      const bool lag_ok = at(i - p) && val(i - p) == val(i - p);
      CHECK(pluss::table::detail::valid_at(lag, i) == lag_ok);
      if (lag_ok) CHECK(vl[k] == val(i - p));
      const bool lead_ok = at(i + p) && val(i + p) == val(i + p);
      CHECK(pluss::table::detail::valid_at(lead, i) == lead_ok);
      if (lead_ok) CHECK(vd[k] == val(i + p));
      const bool r_ok = have && std::isfinite(val(i)) && std::isfinite(val(i - p)) && val(i - p) != 0.0;
      CHECK(pluss::table::detail::valid_at(ret, i) == r_ok);
      if (r_ok) CHECK(vr[k] == val(i) / val(i - p) - 1.0);
      const bool g_ok = have && std::isfinite(val(i)) && std::isfinite(val(i - p)) && val(i) > 0.0 && val(i - p) > 0.0;
      CHECK(pluss::table::detail::valid_at(lg, i) == g_ok);
      if (g_ok) CHECK(vg[k] == std::log(val(i) / val(i - p)));
    }
  }
}

TEST_CASE("exponential mean without adjustment carries over NaN cells", "[ewm][missing]") {
  using pluss::table::Shelf;
  using pluss::table::WindowStatistic;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const std::vector<double> v{nan, nan, 4.0, 6.0, nan, nan, nan, 1.0, 2.0, nan, 8.0};
  const Shelf s(pluss::make_series(v));
  const double alpha = 0.3, beta = 0.7;
  const auto out = s.ts().ewm(alpha, WindowStatistic::Mean, false);
  const auto got = out.as_series().host<double>();
  double w = 0.0;
  bool started = false;
  int gap = 0;
  for (std::size_t i = 0; i < v.size(); ++i) {
    if (v[i] == v[i]) {
      w = started ? (std::pow(beta, gap + 1) * w + alpha * v[i]) / (std::pow(beta, gap + 1) + alpha) : v[i];
      started = true;
      gap = 0;
    } else if (started) {
      ++gap;
    }
    CHECK(pluss::table::detail::valid_at(out, static_cast<std::int64_t>(i)) == started);
    if (started) CHECK(got[i] == Catch::Approx(w).epsilon(1e-12));
  }
}

TEST_CASE("an adjusted exponential variance is the weighted variance of the observed cells", "[ewm][spread]") {
  using pluss::table::Shelf;
  using pluss::table::WindowStatistic;
  std::vector<double> v;
  std::vector<bool> ok;
  for (int i = 0; i < 90; ++i) {
    v.push_back(2.0e3 + std::sin(i * 0.8) * 9.0 + (i % 5));
    ok.push_back(i % 11 != 3);
  }
  const Shelf s(pluss::make_series(v), pluss::make_series(ok));
  const double alpha = 0.2, beta = 0.8;
  for (const bool ignore : {false, true}) {
    for (const bool corrected : {false, true}) {
      const auto out = s.ts().ewm(alpha, WindowStatistic::Var, true, corrected, 1, ignore);
      const auto got = out.as_series().host<double>();
      for (std::size_t i = 0; i < v.size(); ++i) {
        long double sw = 0, sw2 = 0, sx = 0;
        int seen = 0;
        int age = 0;
        for (std::size_t k = i + 1; k-- > 0;) {
          if (!ok[k]) {
            if (!ignore) ++age;
            continue;
          }
          const long double w = std::pow(beta, age);
          sw += w;
          sw2 += w * w;
          sx += w * v[k];
          ++seen;
          ++age;
        }
        if (seen == 0) continue;
        const long double m = sx / sw;
        long double q = 0;
        age = 0;
        for (std::size_t k = i + 1; k-- > 0;) {
          if (!ok[k]) {
            if (!ignore) ++age;
            continue;
          }
          q += std::pow(beta, age) * (v[k] - m) * (v[k] - m);
          ++age;
        }
        double want = static_cast<double>(q / sw);
        if (corrected) want = seen == 1 ? std::numeric_limits<double>::quiet_NaN() : static_cast<double>(want * sw * sw / (sw * sw - sw2));
        CAPTURE(i, ignore, corrected);
        if (want != want) CHECK(got[i] != got[i]);
        else CHECK(got[i] == Catch::Approx(want).epsilon(1e-9).margin(1e-9));
      }
    }
  }
}

TEST_CASE("extract and a regex test over many rows follow each cell", "[extract][regex]") {
  using pluss::table::Shelf;
  std::vector<std::string> text;
  std::vector<bool> ok;
  for (int i = 0; i < 6000; ++i) {
    text.push_back(i % 7 == 0 ? std::string("none here") : "  item-" + std::to_string(i) + " tail" + std::to_string(i % 5));
    ok.push_back(i % 11 != 4);
  }
  const Shelf s(pluss::make_note(text), pluss::make_series(ok));
  const auto frame = s.nt().extract("([a-z]+)-([0-9]+)", {"word", "number"});
  const auto has = s.nt().has("item-[0-9]+ ", pluss::table::TextOptions{true, true});
  const auto folded = s.nt().has("ITEM-[0-9]+ ", pluss::table::TextOptions{true, false});
  const auto words = frame.features("word").as_note();
  const auto numbers = frame.features("number").as_note();
  for (int i = 0; i < 6000; ++i) {
    const bool matches = ok[static_cast<std::size_t>(i)] && i % 7 != 0;
    CHECK(pluss::table::detail::valid_at(frame.features("word"), i) == matches);
    CHECK(pluss::table::detail::valid_at(has, i) == ok[static_cast<std::size_t>(i)]);
    CHECK(pluss::table::detail::valid_at(folded, i) == ok[static_cast<std::size_t>(i)]);
    if (ok[static_cast<std::size_t>(i)]) CHECK(folded.as_series().host<bool>()[static_cast<std::size_t>(i)] == (i % 7 != 0));
    if (matches) {
      CHECK(std::string(words.at(i)) == "item");
      CHECK(std::string(numbers.at(i)) == std::to_string(i));
    }
    if (ok[static_cast<std::size_t>(i)]) CHECK(has.as_series().host<bool>()[static_cast<std::size_t>(i)] == (i % 7 != 0));
  }
}

TEST_CASE("diff of a column follows each pair of cells, with and without a mask", "[diff]") {
  using pluss::table::Shelf;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  std::vector<double> v;
  std::vector<bool> ok;
  for (int i = 0; i < 5000; ++i) {
    v.push_back(i % 97 == 5 ? nan : std::sin(i * 0.3) * 10.0 + i);
    ok.push_back(i % 31 != 7);
  }
  for (const bool masked : {false, true}) {
    const Shelf s = masked ? Shelf(pluss::make_series(v), pluss::make_series(ok)) : Shelf(pluss::make_series(v));
    for (const std::int64_t p : {1, 3, -2, 6000}) {
      const auto out = s.ts().diff(p);
      const auto got = out.as_series().host<double>();
      for (std::int64_t i = 0; i < 5000; ++i) {
        const auto j = i - p;
        const bool in = j >= 0 && j < 5000;
        bool present = in && (!masked || (ok[static_cast<std::size_t>(i)] && ok[static_cast<std::size_t>(j)]));
        double want = 0.0;
        if (present) {
          want = v[static_cast<std::size_t>(i)] - v[static_cast<std::size_t>(j)];
          present = want == want;
        }
        CAPTURE(masked, p, i);
        CHECK(pluss::table::detail::valid_at(out, i) == present);
        if (present) CHECK(got[static_cast<std::size_t>(i)] == want);
      }
    }
  }
}

TEST_CASE("stack of a table over many rows labels each long row with its case and feature, and a pivot reads back the cells", "[stack][pivot]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const int n = 6000;
  std::vector<double> a(n), b(n), r(n), c(n);
  for (int i = 0; i < n; ++i) {
    a[static_cast<std::size_t>(i)] = i * 0.25;
    b[static_cast<std::size_t>(i)] = -static_cast<double>(i) / 3.0;
    r[static_cast<std::size_t>(i)] = i % 100;
    c[static_cast<std::size_t>(i)] = (i / 100) % 3;
  }
  const DataFrame frame({{"a", Shelf(pluss::make_series(a))}, {"b", Shelf(pluss::make_series(b))}});
  const auto stacked = frame.stack();
  REQUIRE(stacked.ncases() == 2 * n);
  const auto values = stacked.features("value").as_series().host<double>();
  const auto labels = stacked.labels().values().as_note();
  for (int i : {0, 1, 17, 2999, 5999}) {
    CHECK(values[static_cast<std::size_t>(i)] == a[static_cast<std::size_t>(i)]);
    CHECK(values[static_cast<std::size_t>(n + i)] == b[static_cast<std::size_t>(i)]);
    CHECK(labels.at(i).find("a") != std::string_view::npos);
    CHECK(labels.at(n + i).find("b") != std::string_view::npos);
  }
  const DataFrame table({{"r", Shelf(pluss::make_series(r))}, {"c", Shelf(pluss::make_series(c))}, {"v", Shelf(pluss::make_series(a))}});
  const auto pivoted = table.pivot_table("r", "c", "v", DataFrame::GroupOp::Sum);
  REQUIRE(pivoted.ncases() == 100);
  // r = 5 appears at rows 5, 105, 205, ...; with c = (i / 100) % 3 the rows of c = 0 are 5, 305, 605, ...
  double expected = 0.0;
  for (int i = 5; i < n; i += 100) if ((i / 100) % 3 == 0) expected += a[static_cast<std::size_t>(i)];
  const auto column0 = pivoted.features("0").as_series().host<double>();
  const auto index = pivoted.labels().values().as_note();
  for (std::int64_t row = 0; row < pivoted.ncases(); ++row) {
    if (index.at(row) == "5") CHECK(column0[static_cast<std::size_t>(row)] == expected);
  }
}

TEST_CASE("put of a column into a labelled table keeps the labels and follows each chosen cell", "[put][labels]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const int n = 5000;
  std::vector<double> a(n), b(n);
  std::vector<bool> a_ok(n), b_ok(n);
  for (int i = 0; i < n; ++i) {
    a[static_cast<std::size_t>(i)] = i;
    b[static_cast<std::size_t>(i)] = -i;
    a_ok[static_cast<std::size_t>(i)] = i % 7 != 3;
    b_ok[static_cast<std::size_t>(i)] = i % 5 != 2;
  }
  const DataFrame left({{"v", Shelf(pluss::make_series(a), pluss::make_series(a_ok))}});
  const DataFrame right({{"v", Shelf(pluss::make_series(b), pluss::make_series(b_ok))}});
  const auto l = left.features("v");
  const auto r = right.features("v");
  // replace the cells of l that are missing, where r has a value
  const Shelf choose(l.isnull().as_series().logical_and(r.notnull().as_series()));
  const auto out = l.put(choose, r);
  const auto values = out.as_series().host<double>();
  const auto valid = out.notnull().as_series().host<bool>();
  for (int i = 0; i < n; ++i) {
    const bool take = !a_ok[static_cast<std::size_t>(i)] && b_ok[static_cast<std::size_t>(i)];
    const bool want_valid = take ? true : a_ok[static_cast<std::size_t>(i)];
    CHECK(valid[static_cast<std::size_t>(i)] == want_valid);
    if (want_valid) CHECK(values[static_cast<std::size_t>(i)] == (take ? b[static_cast<std::size_t>(i)] : a[static_cast<std::size_t>(i)]));
  }
  CHECK(pluss::table::detail::has_labels(out) == pluss::table::detail::has_labels(l));
  const auto updated = left.combine(right, DataFrame::CombineSpec{DataFrame::CombineOp::Update, "_right", false, pluss::table::FrameMatchRule::Unite});
  CHECK(updated.ncases() == n);
  const auto fill = updated.features("v").as_series().host<double>();
  CHECK(fill[3] == b[3]);
  CHECK(fill[4] == a[4]);
}

TEST_CASE("unify follows each key for every kind of join, with number keys of two columns and repeated keys", "[unify]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  std::vector<std::int64_t> lk, lj;
  std::vector<double> lv;
  for (int i = 0; i < 3000; ++i) {
    lk.push_back((i * 7) % 40);
    lj.push_back(i % 3);
    lv.push_back(i);
  }
  std::vector<std::int64_t> rk, rj;
  std::vector<double> ry;
  for (int key = 10; key < 60; ++key)
    for (int j = 0; j < 3; ++j) {
      rk.push_back(key);
      rj.push_back(j);
      ry.push_back(key * 10 + j);
    }
  const DataFrame left({{"k", Shelf(pluss::make_series(lk))}, {"j", Shelf(pluss::make_series(lj))}, {"v", Shelf(pluss::make_series(lv))}});
  const DataFrame right({{"k", Shelf(pluss::make_series(rk))}, {"j", Shelf(pluss::make_series(rj))}, {"y", Shelf(pluss::make_series(ry))}});
  const auto keep_left = left.unify({"k", "j"}, right, {"k", "j"}, "left");
  CHECK(keep_left.ncases() == 3000);
  const auto y = keep_left.features("y").as_series().host<double>();
  const auto ys_valid = keep_left.features("y").notnull().as_series().host<bool>();
  for (int i = 0; i < 3000; ++i) {
    const bool present = lk[static_cast<std::size_t>(i)] >= 10;
    CHECK(ys_valid[static_cast<std::size_t>(i)] == present);
    if (present) CHECK(y[static_cast<std::size_t>(i)] == lk[static_cast<std::size_t>(i)] * 10 + lj[static_cast<std::size_t>(i)]);
  }
  const auto common = left.unify("k", right, "k", "common");
  std::int64_t expected = 0;
  for (int i = 0; i < 3000; ++i) if (lk[static_cast<std::size_t>(i)] >= 10) expected += 3;
  CHECK(common.ncases() == expected);
  const auto outer = left.unify("k", right, "k", "unite");
  CHECK(outer.ncases() == expected + (3000 - expected / 3) + 60);  // pairs, left rows with keys 0..9, right rows with keys 40..59
  CHECK(left.unify("k", right, "k", "left_only").ncases() == 3000 - expected / 3);
  CHECK_THROWS_AS(left.unify("k", right, "k", "common", "_right", "one_to_many"), pluss::Error);
}

TEST_CASE("Label sets, find, has and align agree with a plain scan on number and text labels", "[labels]") {
  using pluss::table::Shelf;
  using pluss::table::DataFrame;
  const auto labelled = [](const Shelf& labels) {
    return Shelf(pluss::series::zeros({labels.size()}, pluss::codem::ScalarType::Int64)).label().set(labels);
  };
  const auto numbers = [](std::vector<std::int64_t> v) { return Shelf(pluss::make_series(std::move(v))); };
  const auto ints = [](const Shelf& s) { return s.as_series().host<std::int64_t>(); };
  const auto a = labelled(numbers({5, 3, 5, 9, 0, 7}));
  const auto b = numbers({7, 5, 11, 7, 2});
  CHECK(ints(a.label().unite(b)) == std::vector<std::int64_t>{5, 3, 9, 0, 7, 11, 2});
  CHECK(ints(a.label().intersect(b)) == std::vector<std::int64_t>{5, 7});
  CHECK(ints(a.label().diff(b)) == std::vector<std::int64_t>{3, 9, 0});
  CHECK(ints(a.label().symdiff(b)) == std::vector<std::int64_t>{3, 9, 0, 11, 2});
  CHECK(ints(a.label().find(b)) == std::vector<std::int64_t>{5, 0, -1, 5, -1});
  CHECK(numbers({5, 3, 5, 9, 0, 7}).has(b).as_series().host<bool>() == std::vector<bool>{true, false, true, false, false, true});
  const auto t = labelled(Shelf(pluss::make_note(std::vector<std::string>{"x", "y", "x", "z"})));
  const Shelf wanted(pluss::make_note(std::vector<std::string>{"z", "q", "x"}));
  CHECK(ints(t.label().find(wanted)) == std::vector<std::int64_t>{3, -1, 0});
  // a number column against values of another type keeps comparing each value (an integer cell equals the same float), and NaN cells are compared as before
  CHECK(numbers({1, 2, 3}).has(Shelf(pluss::make_series(std::vector<double>{2.0}))).as_series().host<bool>() == std::vector<bool>{false, true, false});
  CHECK(Shelf(pluss::make_series(std::vector<double>{0.0, 1.5, -0.0})).has(Shelf(pluss::make_series(std::vector<double>{-0.0}))).as_series().host<bool>() ==
        std::vector<bool>{true, false, true});
  // the same table aligned twice to the same new labels gives every column the same pairing
  const auto two = DataFrame({{"p", numbers({1, 2, 3, 4})}, {"q", numbers({5, 6, 7, 8})}}).labels().set(numbers({4, 3, 3, 9}));
  const auto moved_two = two.labels().align(numbers({3, 3, 3, 4}));
  CHECK(ints(moved_two.features("p")).front() == 2);
  CHECK(ints(moved_two.features("q")).front() == 6);
  CHECK(moved_two.features("p").notnull().as_series().host<bool>() == std::vector<bool>{true, true, false, true});
  CHECK_FALSE(a.label().monotonic(true, false));
  const auto sorted = labelled(numbers({1, 2, 2, 4}));
  CHECK(sorted.label().monotonic(true, false));
  CHECK_FALSE(sorted.label().monotonic(true, true));
  // aligned to new labels: the second 5 of the target has no second 5 in the source, so it is missing
  const auto source = labelled(numbers({10, 20, 30, 20}));
  const auto moved = source.align(numbers({20, 10, 20, 20, 99}), pluss::table::AlignOptions{.align = pluss::table::AlignBy::Caselbl});
  CHECK(moved.size() == 5);
  CHECK(moved.notnull().as_series().host<bool>() == std::vector<bool>{true, true, true, false, false});
}

TEST_CASE("DataFrame: sorting by two case levels orders each level as numbers", "[labels]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const DataFrame df({{"g", Shelf(pluss::make_series(std::vector<std::int64_t>{10, 2, 10, 1, 2, 1}))},
                      {"h", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 5, 0, 9, 3, 2}))},
                      {"v", Shelf(pluss::make_series(std::vector<double>{0, 1, 2, 3, 4, 5}))}});
  const auto sorted = df.labels().set({"g", "h"}).labels().sort();
  CHECK(sorted.features("v").as_series().host<double>() == std::vector<double>{5, 3, 4, 1, 2, 0});
}

TEST_CASE("Resampling: sum and mean skip the missing cells of a bucket, and an empty bucket sums to 0", "[resample]") {
  using pluss::table::Shelf;
  const Shelf axis(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T00:01:00Z", "2024-01-01T00:02:00Z",
                                         "2024-01-01T00:07:00Z", "2024-01-01T00:20:00Z"}));
  // the second cell and the last cell are missing; the 00:10 and 00:15 buckets have no observation at all
  const Shelf values(pluss::make_series(std::vector<double>{1.0, 2.0, 4.0, 8.0, 16.0}),
                     pluss::make_series(std::vector<bool>{true, false, true, true, false}));
  const auto sum = values.ts().resample(axis, "5min").sum().as_series().host<double>();
  CHECK(sum == std::vector<double>{5.0, 8.0, 0.0, 0.0, 0.0});
  const auto mean = values.ts().resample(axis, "5min").mean().as_series().host<double>();
  CHECK(mean[0] == 2.5);
  CHECK(mean[1] == 8.0);
  CHECK(std::isnan(mean[2]));
  CHECK(std::isnan(mean[4]));
  const auto count = values.ts().resample(axis, "5min").count().as_series().host<std::int64_t>();
  CHECK(count == std::vector<std::int64_t>{2, 1, 0, 0, 0});
}

TEST_CASE("Time series: fill_gaps fills masked cells and NaN forward and backward, and leaves a gap with nothing to fill from", "[timeseries]") {
  using pluss::table::Shelf;
  using pluss::subsp::stats::ts::GapFillMode;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const Shelf values(pluss::make_series(std::vector<double>{9.0, 1.0, 7.0, nan, 4.0, 8.0}),
                     pluss::make_series(std::vector<bool>{false, true, false, true, true, false}));
  const auto forward = values.ts().fill_gaps();
  CHECK(forward.notnull().as_series().host<bool>() == std::vector<bool>{false, true, true, true, true, true});
  CHECK(forward.as_series().host<double>()[1] == 1.0);
  CHECK(forward.as_series().host<double>()[2] == 1.0);
  CHECK(forward.as_series().host<double>()[3] == 1.0);
  CHECK(forward.as_series().host<double>()[5] == 4.0);
  const auto backward = values.ts().fill_gaps(GapFillMode::Backward);
  CHECK(backward.notnull().as_series().host<bool>() == std::vector<bool>{true, true, true, true, true, false});
  CHECK(backward.as_series().host<double>()[0] == 1.0);
  CHECK(backward.as_series().host<double>()[2] == 4.0);
  CHECK(backward.as_series().host<double>()[3] == 4.0);
}

TEST_CASE("Time series: aligning on exact instants pairs repeated instants in order and skips missing instants", "[timeseries]") {
  using pluss::table::Shelf;
  using pluss::table::TsAlignMode;
  const Shelf left_axis(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T00:00:00Z", "2024-01-01T00:00:00Z",
                                              "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"}));
  const Shelf right_axis(pluss::make_timeline({"2024-01-03T00:00:00Z", "2024-01-01T00:00:00Z", "2024-01-01T00:00:00Z",
                                               "2024-01-04T00:00:00Z"}));
  const Shelf right(pluss::make_series(std::vector<double>{30.0, 10.0, 11.0, 40.0}),
                    pluss::make_series(std::vector<bool>{true, true, false, true}));
  const auto aligned = right.ts().align_to(right_axis, left_axis, TsAlignMode::Exact);
  // the first left 00:00 takes the first right 00:00 (10), the second takes the second (masked), the third has none
  CHECK(aligned.notnull().as_series().host<bool>() == std::vector<bool>{true, false, false, false, true});
  CHECK(aligned.as_series().host<double>()[0] == 10.0);
  CHECK(aligned.as_series().host<double>()[4] == 30.0);
}

TEST_CASE("Time series: zscore_rolling skips a missing cell, and its own cell is missing", "[timeseries]") {
  using pluss::table::Shelf;
  const Shelf values(pluss::make_series(std::vector<double>{10.0, 20.0, 30.0, 40.0, 50.0}),
                     pluss::make_series(std::vector<bool>{true, false, true, true, true}));
  const auto z = values.ts().zscore_rolling(3);
  CHECK(z.notnull().as_series().host<bool>() == std::vector<bool>{false, false, true, true, true});
  const auto v = z.as_series().host<double>();
  CHECK(v[2] == Catch::Approx(0.7071067811865476));
  CHECK(v[3] == Catch::Approx(0.7071067811865476));
  CHECK(v[4] == Catch::Approx(1.0));
}

TEST_CASE("Casting text to a timeline reads the zone suffix forms Z, +HH:MM and -HHMM", "[cast]") {
  using pluss::table::Shelf;
  using pluss::table::TimeUnit;
  const Shelf text(pluss::make_note({"2024-01-01T00:00:00Z", "2024-01-01T00:00:00+05:30", "2024-01-01 00:00:00-0130", "2024/01/01",
                                     "2024-01-01T00:00Z", "2024-01-01T00:00:00.5Z"}));
  const auto seconds = text.cast().timeline().tl().epoch(TimeUnit::Seconds).as_series().host<double>();
  CHECK(seconds[0] == 1704067200.0);
  CHECK(seconds[1] == 1704067200.0 - 19800.0);
  CHECK(seconds[2] == 1704067200.0 + 5400.0);
  CHECK(seconds[3] == 1704067200.0);
  CHECK(seconds[4] == 1704067200.0);
  CHECK(seconds[5] == 1704067200.0);
  CHECK(text.cast().timeline().tl().epoch(TimeUnit::Millis).as_series().host<double>()[5] == 1704067200500.0);
  CHECK_THROWS_AS(Shelf(pluss::make_note({"2024-01-01T00:00:00+2530"})).cast().timeline(), pluss::Error);
}

TEST_CASE("fillnull_ fills the missing cells and keeps the others, as fillnull does", "[fillnull]") {
  using pluss::table::Shelf;
  const Shelf column(pluss::make_series(std::vector<double>{1.0, 2.0, 3.0, 4.0}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  Shelf in_place = column;
  in_place.fillnull_(0.0);
  const auto filled = in_place.as_series().host<double>();
  CHECK(filled[0] == 1.0);
  CHECK(filled[1] == 0.0);
  CHECK(filled[2] == 3.0);
  CHECK(filled[3] == 4.0);
}

TEST_CASE("A frame compares equal cell by cell, with missing numbers equal and one changed cell found", "[equals][query]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const DataFrame left({{"x", Shelf(pluss::make_series(std::vector<double>{1.0, nan, 0.0, 4.0}))},
                        {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4}))},
                        {"t", Shelf(pluss::make_note({"a", "b", "c", "d"}))}});
  const DataFrame same({{"x", Shelf(pluss::make_series(std::vector<double>{1.0, nan, -0.0, 4.0}))},
                        {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4}))},
                        {"t", Shelf(pluss::make_note({"a", "b", "c", "d"}))}});
  const DataFrame other_number({{"x", Shelf(pluss::make_series(std::vector<double>{1.0, nan, 0.0, 4.5}))},
                                {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4}))},
                                {"t", Shelf(pluss::make_note({"a", "b", "c", "d"}))}});
  const DataFrame other_text({{"x", Shelf(pluss::make_series(std::vector<double>{1.0, nan, 0.0, 4.0}))},
                              {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4}))},
                              {"t", Shelf(pluss::make_note({"a", "b", "c", "e"}))}});
  CHECK(left.equals(same));
  CHECK_FALSE(left.equals(other_number));
  CHECK_FALSE(left.equals(other_text));

  const DataFrame holes({{"v", Shelf(pluss::make_series(std::vector<double>{1.0, 9.0, 3.0, 9.0}),
                                      pluss::make_series(std::vector<bool>{true, false, true, false}))},
                         {"k", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4}))}});
  const auto kept = holes.query("v > 0");
  CHECK(kept.ncases() == 2);
  CHECK(kept.features("k").as_series().host<std::int64_t>()[1] == 3);
}

TEST_CASE("One-hot encoding names each indicator by the plain text of its level", "[encode]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const DataFrame frame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Accra"}))},
                         {"rank", Shelf(pluss::make_series(std::vector<std::int64_t>{3, 1, 3}))}});
  const auto text_names = frame.encode("city").features();
  CHECK(text_names == std::vector<std::string>{"city_Accra", "city_Tema", "rank"});
  const auto number_names = frame.encode("rank").features();
  CHECK(number_names == std::vector<std::string>{"city", "rank_3", "rank_1"});
}

TEST_CASE("unstack puts each pivoted value under its own column, in sorted order, with a gap left missing", "[unstack]") {
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  // 'mid' is met before 'final', so the sorted columns (final, mid) come in a different order than the values were first seen.
  const DataFrame grades = DataFrame({{"student", Shelf(pluss::make_note({"Ada", "Ada", "Kojo", "Kojo", "Esi"}))},
                                      {"term", Shelf(pluss::make_note({"mid", "final", "mid", "final", "mid"}))},
                                      {"score", Shelf(pluss::make_series(std::vector<double>{88.0, 91.0, 84.0, 89.0, 70.0}))}})
                               .labels().set({"student", "term"}, true, "|");
  const auto wide = grades.unstack("term");
  REQUIRE(wide.ncases() == 3);
  const auto final_scores = wide.features("final");
  const auto mid_scores = wide.features("mid");
  CHECK(final_scores.as_series().host<double>()[0] == 91.0);
  CHECK(final_scores.as_series().host<double>()[1] == 89.0);
  CHECK(final_scores.isnull().as_series().host<bool>()[2]);
  CHECK(mid_scores.as_series().host<double>()[0] == 88.0);
  CHECK(mid_scores.as_series().host<double>()[1] == 84.0);
  CHECK(mid_scores.as_series().host<double>()[2] == 70.0);
  CHECK(wide.features() == std::vector<std::string>{"final", "mid"});
}

TEST_CASE("A text file read with a tab separator keeps its empty cells", "[loader]") {
  using pluss::table::DataFrame;
  const std::string path = "tab_separated_with_gap.txt";
  {
    std::ofstream file(path);
    file << "id\tcity\tamount\tqty\n0\tAccra\t0.5\t1\n1\tTema\t\t14\n2\tKumasi\t3.5\t\n";
  }
  const auto frame = DataFrame::load_txt(path, pluss::loader::Config{{"sep", std::string("\t")}});
  REQUIRE(frame.ncases() == 3);
  REQUIRE(frame.nfeatures() == 4);
  CHECK(frame.features("amount").isnull().as_series().host<bool>()[1]);
  CHECK(frame.features("qty").as_series().host<double>()[1] == 14.0);
  CHECK(frame.features("qty").isnull().as_series().host<bool>()[2]);
  std::remove(path.c_str());
}

TEST_CASE("A large frame compares column by column, side by side, and finds one changed number or text cell", "[equals]") {
  const std::int64_t n = 250000;
  std::vector<double> x(static_cast<std::size_t>(n)), y(static_cast<std::size_t>(n));
  std::vector<std::string> t(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) {
    x[static_cast<std::size_t>(i)] = static_cast<double>(i % 977) / 7.0;
    y[static_cast<std::size_t>(i)] = static_cast<double>(i % 31);
    t[static_cast<std::size_t>(i)] = "c" + std::to_string(i % 50);
  }
  const DataFrame left({{"x", Shelf(pluss::make_series(x))}, {"y", Shelf(pluss::make_series(y))}, {"t", Shelf(pluss::make_note(t))}});
  CHECK(left.equals(left.copy()));
  auto y2 = y;
  y2.back() += 1.0;
  CHECK_FALSE(left.equals(DataFrame({{"x", Shelf(pluss::make_series(x))}, {"y", Shelf(pluss::make_series(y2))}, {"t", Shelf(pluss::make_note(t))}})));
  auto t2 = t;
  t2.back() = "other";
  CHECK_FALSE(left.equals(DataFrame({{"x", Shelf(pluss::make_series(x))}, {"y", Shelf(pluss::make_series(y))}, {"t", Shelf(pluss::make_note(t2))}})));
  // a cell that is missing on one side only, under an equal value, is a difference
  std::vector<bool> keep(static_cast<std::size_t>(n), true);
  keep[100] = false;
  CHECK_FALSE(left.equals(DataFrame({{"x", Shelf(pluss::make_series(x), pluss::make_series(keep))}, {"y", Shelf(pluss::make_series(y))}, {"t", Shelf(pluss::make_note(t))}})));
}

TEST_CASE("A run of cases taken by slice holds the cells that taking those positions holds", "[case]") {
  const std::int64_t n = 200000;
  std::vector<double> x(static_cast<std::size_t>(n));
  std::vector<std::string> t(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) {
    x[static_cast<std::size_t>(i)] = static_cast<double>(i);
    t[static_cast<std::size_t>(i)] = "r" + std::to_string(i % 13);
  }
  std::vector<bool> keep(static_cast<std::size_t>(n), true);
  keep[1500] = false;
  const DataFrame frame({{"x", Shelf(pluss::make_series(x), pluss::make_series(keep))}, {"t", Shelf(pluss::make_note(t))}});
  std::vector<std::int64_t> positions;
  for (std::int64_t i = 1000; i < 101000; ++i) positions.push_back(i);
  const auto sliced = frame.case_study().slice(1000, 101000);
  const auto taken = frame.case_study().take(positions);
  REQUIRE(sliced.ncases() == 100000);
  CHECK(sliced.equals(taken));
  CHECK(sliced.features("x").isnull().as_series().host<bool>()[500]);
  CHECK(sliced.features("t").as_note().at(99999) == t[100999]);
}

TEST_CASE("map keeps a missing cell missing and packs the results of the others", "[map]") {
  using pluss::table::ShelfValue;
  const Shelf column(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  const auto doubled = column.map([](const ShelfValue& v) { return ShelfValue(Shelf(pluss::make_series(std::vector<double>{v.to_dbl() * 2.0}))); });
  REQUIRE(doubled.size() == 4);
  CHECK(doubled.notnull().as_series().host<bool>() == std::vector<bool>{true, false, true, true});
  CHECK(doubled.as_series().host<double>()[0] == 2.0);
  CHECK(doubled.as_series().host<double>()[2] == 6.0);
  CHECK(doubled.as_series().host<double>()[3] == 8.0);
  const auto texts = column.map([](const ShelfValue& v) { return ShelfValue(Shelf(pluss::make_note(std::vector<std::string>{v.to_str() + "!"}))); });
  CHECK(texts.notnull().as_series().host<bool>() == std::vector<bool>{true, false, true, true});
  CHECK(texts.as_note().at(3) == "4!");
}

TEST_CASE("A frame aligned or resampled on a time axis gives each column what that column gives alone", "[timeseries]") {
  using pluss::table::TsAlignMode;
  const Shelf axis(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T01:00:00Z", "2024-01-01T03:00:00Z", "2024-01-01T04:30:00Z",
                                         "2024-01-01T07:00:00Z"}));
  const Shelf target(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-01T01:00:00Z", "2024-01-01T02:00:00Z", "2024-01-01T03:00:00Z",
                                           "2024-01-01T04:00:00Z", "2024-01-01T05:00:00Z", "2024-01-01T07:00:00Z", "2024-01-01T08:00:00Z"}));
  const Shelf a(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}), pluss::make_series(std::vector<bool>{true, true, false, true, true}));
  const Shelf b(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  const DataFrame frame({{"a", a}, {"b", b}});
  const auto same_cells = [](const Shelf& lhs, const Shelf& rhs) {
    REQUIRE(lhs.size() == rhs.size());
    const auto lm = lhs.notnull().as_series().host<bool>();
    const auto rm = rhs.notnull().as_series().host<bool>();
    CHECK(lm == rm);
    const auto lv = lhs.as_series().host<double>();
    const auto rv = rhs.as_series().host<double>();
    for (std::int64_t i = 0; i < lhs.size(); ++i) {
      if (lm[static_cast<std::size_t>(i)]) CHECK(lv[static_cast<std::size_t>(i)] == rv[static_cast<std::size_t>(i)]);
    }
  };
  for (const auto mode : {TsAlignMode::Exact, TsAlignMode::Backward, TsAlignMode::Forward, TsAlignMode::Nearest}) {
    const auto framed = frame.ts({.axis = axis}).align_to(target, mode);
    same_cells(framed.features("a"), a.ts().align_to(axis, target, mode));
    same_cells(framed.features("b"), b.ts().align_to(axis, target, mode));
  }
  const auto filled = frame.ts({.axis = axis}).resample("1h").ffill();
  same_cells(filled.features("a"), a.ts().resample(axis, "1h").ffill());
  same_cells(filled.features("b"), b.ts().resample(axis, "1h").ffill());
  const auto back = frame.ts({.axis = axis}).resample("1h").bfill();
  same_cells(back.features("a"), a.ts().resample(axis, "1h").bfill());
  const auto near = frame.ts({.axis = axis}).resample("1h").nearest();
  same_cells(near.features("b"), b.ts().resample(axis, "1h").nearest());
  const auto gaps = frame.ts({.axis = axis}).resample("1h").asfreq();
  same_cells(gaps.features("a"), a.ts().resample(axis, "1h").asfreq());
  same_cells(gaps.features("b"), b.ts().resample(axis, "1h").asfreq());
  CHECK(gaps.ncases() == 8);
}

TEST_CASE("tally counts equal key cells together, a missing key as its own value unless dropped", "[tally]") {
  const DataFrame frame({{"k", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 1, 2, 1, 3}),
                                      pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
                         {"t", Shelf(pluss::make_note({"a", "b", "a", "b", "c", "x"}))}});
  const auto one = frame.tally("k");
  REQUIRE(one.ncases() == 2);
  CHECK(one.features("count").as_series().host<std::int64_t>() == std::vector<std::int64_t>{3, 2});
  CHECK(one.features("k").as_series().host<std::int64_t>()[0] == 1);
  const auto kept = frame.tally("k", 0, false);
  REQUIRE(kept.ncases() == 3);
  CHECK(kept.features("count").as_series().host<std::int64_t>() == std::vector<std::int64_t>{3, 2, 1});
  CHECK(kept.features("k").isnull().as_series().host<bool>()[2]);
  const auto two = frame.tally(std::vector<std::string_view>{"k", "t"});
  REQUIRE(two.ncases() == 3);
  CHECK(two.features("count").as_series().host<std::int64_t>() == std::vector<std::int64_t>{2, 2, 1});
  CHECK(two.features("t").as_note().at(0) == "a");
  CHECK(two.features("t").as_note().at(2) == "c");
}

TEST_CASE("Frames pair cases by label, the n-th repeat with the n-th repeat, whichever side is kept", "[match]") {
  using pluss::table::FrameMatchOptions;
  using pluss::table::FrameMatchRule;
  const DataFrame left({{"v", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))}}, Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 2, 3})));
  const DataFrame right({{"w", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0, 14.0}))}},
                        Shelf(pluss::make_series(std::vector<std::int64_t>{2, 2, 2, 4, 1})));
  const auto kept_left = left.match(right, FrameMatchOptions{.cases = FrameMatchRule::KeepLeft});
  REQUIRE(kept_left.right.ncases() == 4);
  const auto w = kept_left.right.features("w");
  CHECK(w.as_series().host<double>()[0] == 14.0);
  CHECK(w.as_series().host<double>()[1] == 10.0);
  CHECK(w.as_series().host<double>()[2] == 11.0);
  CHECK(w.isnull().as_series().host<bool>()[3]);
  const auto kept_right = left.match(right, FrameMatchOptions{.cases = FrameMatchRule::KeepRight});
  REQUIRE(kept_right.left.ncases() == 5);
  const auto v = kept_right.left.features("v");
  CHECK(v.as_series().host<double>()[0] == 2.0);
  CHECK(v.as_series().host<double>()[1] == 3.0);
  CHECK(v.isnull().as_series().host<bool>()[2]);
  CHECK(v.isnull().as_series().host<bool>()[3]);
  CHECK(v.as_series().host<double>()[4] == 1.0);
  const auto common = left.match(right, FrameMatchOptions{.cases = FrameMatchRule::Common});
  CHECK(common.left.ncases() == 3);
  const auto all = left.match(right, FrameMatchOptions{.cases = FrameMatchRule::Unite});
  REQUIRE(all.right.ncases() == 6);
  CHECK(all.right.features("w").as_series().host<double>()[4] == 12.0);
  CHECK(all.right.features("w").as_series().host<double>()[5] == 13.0);
  CHECK(all.left.features("v").isnull().as_series().host<bool>()[5]);
}

TEST_CASE("align takes each cell from its label, keeps a missing cell missing and fills only the labels with no cell", "[align]") {
  const DataFrame frame({{"v", Shelf(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series(std::vector<bool>{true, false, true}))},
                         {"n", Shelf(pluss::make_series({7.0, 8.0, 9.0}))}},
                        Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3})));
  const Shelf target(pluss::make_series(std::vector<std::int64_t>{2, 1, 9}));
  const auto aligned = frame.align(target);
  CHECK(aligned.features("v").notnull().as_series().host<bool>() == std::vector<bool>{false, true, false});
  CHECK(aligned.features("v").as_series().host<double>()[1] == 1.0);
  CHECK(aligned.features("n").notnull().as_series().host<bool>() == std::vector<bool>{true, true, false});
  CHECK(aligned.features("n").as_series().host<double>()[0] == 8.0);
  const auto filled = frame.align(DataFrame::AlignSpec{.label = target, .fill = 0.0});
  CHECK(filled.features("n").notnull().as_series().host<bool>() == std::vector<bool>{true, true, true});
  CHECK(filled.features("n").as_series().host<double>()[2] == 0.0);
  CHECK(filled.features("v").notnull().as_series().host<bool>() == std::vector<bool>{false, true, true});
}

TEST_CASE("stack lays the feature names beside their values, block by block", "[stack]") {
  const DataFrame frame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}, {"b", Shelf(pluss::make_series({3.0, 4.0}))}});
  const auto stacked = frame.stack();
  REQUIRE(stacked.ncases() == 4);
  CHECK(stacked.features("value").as_series().host<double>() == std::vector<double>{1.0, 2.0, 3.0, 4.0});
  CHECK(stacked.labels().part("feature").as_note().at(0) == "a");
  CHECK(stacked.labels().part("feature").as_note().at(1) == "a");
  CHECK(stacked.labels().part("feature").as_note().at(2) == "b");
  CHECK(stacked.labels().part("feature").as_note().at(3) == "b");
}

TEST_CASE("A delimited text file is read as the same table as the same file read as csv", "[loader]") {
  const std::string path = "delimited_text_same_as_csv.txt";
  {
    std::ofstream file(path);
    file << "id,city,amount\n0,Accra,0.5\n1,Tema,\n2,Kumasi,3.5\n";
  }
  const auto as_text = DataFrame::load_txt(path, pluss::loader::Config{});
  const auto as_csv = DataFrame::load_csv(path, pluss::loader::Config{});
  CHECK(as_text.equals(as_csv));
  CHECK(as_text.nfeatures() == 3);
  {
    std::ofstream file(path);
    file << "a b c\n1 2 3\n4 5 6\n";
  }
  const auto spaced = DataFrame::load_txt(path, pluss::loader::Config{});
  CHECK(spaced.nfeatures() == 3);
  CHECK(spaced.features("b").as_series().host<double>()[1] == 5.0);
  std::remove(path.c_str());
}

TEST_CASE("query decides a number column against a number for every case at once, as it would case by case", "[query]") {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const DataFrame frame({{"x", Shelf(pluss::make_series(std::vector<double>{1.0, 2.0, nan, 4.0, 5.0}),
                                      pluss::make_series(std::vector<bool>{true, true, true, true, false}))},
                         {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4, 5}))},
                         {"f", Shelf(pluss::make_series(std::vector<float>{0.5f, 1.5f, 2.5f, 3.5f, 4.5f}))}});
  const auto ns = [](const DataFrame& kept) { return kept.features("n").as_series().host<std::int64_t>(); };
  CHECK(ns(frame.query("x > 1")) == std::vector<std::int64_t>{2, 4});
  CHECK(ns(frame.query("x != 2")) == std::vector<std::int64_t>{1, 3, 4});
  CHECK(ns(frame.query("n <= 2 or x >= 4")) == std::vector<std::int64_t>{1, 2, 4});
  CHECK(ns(frame.query("f < 2")) == std::vector<std::int64_t>{1, 2});
  CHECK(ns(frame.query("n == 3")) == std::vector<std::int64_t>{3});
  CHECK(ns(frame.query("not (x > 1) and n > 1")) == std::vector<std::int64_t>{3, 5});
}

TEST_CASE("DataFrame::select checks the case labels of its choices whole and still refuses choices with other labels", "[select]") {
  const std::int64_t n = 1000;
  std::vector<double> a(static_cast<std::size_t>(n)), b(static_cast<std::size_t>(n)), q(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) { a[static_cast<std::size_t>(i)] = 1.0; b[static_cast<std::size_t>(i)] = 2.0; q[static_cast<std::size_t>(i)] = static_cast<double>(i % 10); }
  const DataFrame one({{"x", Shelf(pluss::make_series(a))}});
  const DataFrame two({{"x", Shelf(pluss::make_series(b))}});
  const DataFrame none({{"x", Shelf(pluss::make_series(std::vector<double>(static_cast<std::size_t>(n), -1.0)))}});
  const Shelf quantity(pluss::make_series(q));
  const auto picked = DataFrame::select({quantity < 3.0, quantity < 6.0}, {one, two}, none);
  const auto x = picked.features("x").as_series().host<double>();
  CHECK(x[0] == 1.0);
  CHECK(x[4] == 2.0);
  CHECK(x[8] == -1.0);
  std::vector<std::string> names(static_cast<std::size_t>(n));
  for (std::int64_t i = 0; i < n; ++i) names[static_cast<std::size_t>(i)] = "case" + std::to_string(i);
  const DataFrame named({{"x", Shelf(pluss::make_series(b))}}, Shelf(pluss::make_note(names)));
  CHECK_THROWS_AS(DataFrame::select({quantity < 3.0}, {named}, none), pluss::Error);
}

TEST_CASE("A one-cell value reads its number where it is", "[value]") {
  using pluss::table::ShelfValue;
  CHECK(ShelfValue(Shelf(pluss::make_series(std::vector<double>{2.5}))).to_dbl() == 2.5);
  CHECK(ShelfValue(Shelf(pluss::make_series(std::vector<float>{1.5f}))).to_dbl() == 1.5);
  CHECK(ShelfValue(Shelf(pluss::make_series(std::vector<std::int64_t>{7}))).to_int() == 7);
  CHECK(ShelfValue(Shelf(pluss::make_series(std::vector<std::int32_t>{-3}))).to_int() == -3);
  CHECK(ShelfValue(Shelf(pluss::make_series(std::vector<std::int64_t>{7}))).to_dbl() == 7.0);
}

TEST_CASE("bucketize puts each value in its bin by the edge rule, and leaves NaN, missing and outside values without one", "[bucketize]") {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const Shelf x(pluss::make_series(std::vector<double>{0.0, 5.0, 10.0, 10.5, 20.0, 30.0, 31.0, -1.0, nan, 15.0}),
                pluss::make_series(std::vector<bool>{true, true, true, true, true, true, true, true, true, false}));
  const std::vector<double> edges{0.0, 10.0, 20.0, 30.0};
  const std::vector<std::int64_t> labels{1, 2, 3};
  const auto flags = [](const Shelf& s) { return s.notnull().as_series().host<bool>(); };
  const auto closed_right = x.bucketize(edges, labels, true, true);
  CHECK(flags(closed_right) == std::vector<bool>{true, true, true, true, true, true, false, false, false, false});
  CHECK(closed_right.as_series().host<std::int64_t>()[0] == 1);
  CHECK(closed_right.as_series().host<std::int64_t>()[2] == 1);
  CHECK(closed_right.as_series().host<std::int64_t>()[3] == 2);
  CHECK(closed_right.as_series().host<std::int64_t>()[4] == 2);
  CHECK(closed_right.as_series().host<std::int64_t>()[5] == 3);
  const auto open_lowest = x.bucketize(edges, labels, true, false);
  CHECK(flags(open_lowest) == std::vector<bool>{false, true, true, true, true, true, false, false, false, false});
  const auto closed_left = x.bucketize(edges, labels, false, false);
  CHECK(flags(closed_left) == std::vector<bool>{true, true, true, true, true, false, false, false, false, false});
  CHECK(closed_left.as_series().host<std::int64_t>()[2] == 2);
  CHECK(closed_left.as_series().host<std::int64_t>()[4] == 3);
  // the same whole numbers as a type the single pass does not read give the same bins
  const std::vector<std::int32_t> whole{-1, 0, 5, 10, 11, 20, 30, 31, 25, 9};
  std::vector<std::int16_t> narrow(whole.begin(), whole.end());
  for (const bool right : {true, false}) {
    for (const bool lowest : {true, false}) {
      const auto a = Shelf(pluss::make_series(whole)).bucketize(edges, labels, right, lowest);
      const auto b = Shelf(pluss::make_series(narrow)).bucketize(edges, labels, right, lowest);
      CHECK(flags(a) == flags(b));
      for (std::size_t i = 0; i < whole.size(); ++i) {
        if (flags(a)[i]) CHECK(a.as_series().host<std::int64_t>()[i] == b.as_series().host<std::int64_t>()[i]);
      }
    }
  }
}

TEST_CASE("fill_gaps with zero or a constant replaces each masked or NaN cell and leaves the others", "[timeseries]") {
  using pluss::subsp::stats::ts::GapFillMode;
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const Shelf column(pluss::make_series(std::vector<double>{1.0, nan, 3.0, 4.0, 5.0}), pluss::make_series(std::vector<bool>{true, true, true, false, true}));
  const auto zeroed = column.ts().fill_gaps(GapFillMode::Zero);
  CHECK(zeroed.as_series().host<double>() == std::vector<double>{1.0, 0.0, 3.0, 0.0, 5.0});
  CHECK(zeroed.notnull().as_series().host<bool>() == std::vector<bool>{true, true, true, true, true});
  const auto constant = column.ts().fill_gaps(GapFillMode::Constant, -7.5);
  CHECK(constant.as_series().host<double>() == std::vector<double>{1.0, -7.5, 3.0, -7.5, 5.0});
  CHECK_THROWS_AS(column.ts().fill_gaps(GapFillMode::Constant), pluss::Error);
}

TEST_CASE("weigh skips masked and NaN cells, and reports a window only when enough cells are present", "[weigh]") {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const Shelf x(pluss::make_series(std::vector<double>{1.0, nan, 3.0, 4.0, 5.0}), pluss::make_series(std::vector<bool>{true, true, true, true, false}));
  const std::vector<double> weights{1.0, 2.0};
  const auto close = [](double a, double b) { return std::abs(a - b) < 1e-12; };
  const auto sums = x.weigh(weights, pluss::table::WindowStatistic::Sum, 1);
  const auto sum_values = sums.as_series().host<double>();
  const auto sum_present = sums.notnull().as_series().host<bool>();
  CHECK(sum_present == std::vector<bool>{true, true, true, true, true});
  CHECK(close(sum_values[0], 2.0));   // only the newest cell is present: 1 * 2
  CHECK(close(sum_values[1], 1.0));   // the NaN cell carries no weight: 1 * 1
  CHECK(close(sum_values[2], 6.0));   // 3 * 2
  CHECK(close(sum_values[3], 11.0));  // 3 * 1 + 4 * 2
  CHECK(close(sum_values[4], 4.0));   // the masked cell is absent: 4 * 1
  const auto means = x.weigh(weights, pluss::table::WindowStatistic::Mean, 2);
  CHECK(means.notnull().as_series().host<bool>() == std::vector<bool>{false, false, false, true, false});
  CHECK(close(means.as_series().host<double>()[3], 11.0 / 3.0));
  const auto spread = x.weigh(weights, pluss::table::WindowStatistic::Var, 2);
  // window of cells 3 and 4: mean 11/3, weighted spread (3 - 11/3)^2 * 1 + (4 - 11/3)^2 * 2 over 3
  CHECK(close(spread.as_series().host<double>()[3], ((3.0 - 11.0 / 3.0) * (3.0 - 11.0 / 3.0) + 2.0 * (4.0 - 11.0 / 3.0) * (4.0 - 11.0 / 3.0)) / 3.0));
  const auto deviation = x.weigh(weights, pluss::table::WindowStatistic::Std, 2);
  CHECK(close(deviation.as_series().host<double>()[3], std::sqrt(spread.as_series().host<double>()[3])));
  // whole numbers take the general route and give the same values
  const Shelf whole(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4, 5}));
  const Shelf real(pluss::make_series(std::vector<double>{1, 2, 3, 4, 5}));
  for (const auto statistic : {pluss::table::WindowStatistic::Sum, pluss::table::WindowStatistic::Mean, pluss::table::WindowStatistic::Var, pluss::table::WindowStatistic::Std}) {
    const auto a = whole.weigh(weights, statistic, 1);
    const auto b = real.weigh(weights, statistic, 1);
    CHECK(a.notnull().as_series().host<bool>() == b.notnull().as_series().host<bool>());
    for (std::size_t i = 0; i < 5; ++i) CHECK(close(a.as_series().host<double>()[i], b.as_series().host<double>()[i]));
  }
}

TEST_CASE("text keys group, count and pivot by value, in the order they first appear", "[group][pivot][contingency]") {
  const DataFrame df({{"city", Shelf(pluss::make_note(std::vector<std::string>{"x", "y", "x", "y", "x", "z"}))},
                      {"ch", Shelf(pluss::make_note(std::vector<std::string>{"p", "p", "q", "p", "q", "q"}))},
                      {"v", Shelf(pluss::make_series(std::vector<double>{1, 2, 3, 4, 5, 6}))}});
  const auto counts = df.contingency("city", "ch").to_frame();
  CHECK(counts.features("p").as_series().to(pluss::codem::ScalarType::Int64).host<std::int64_t>() == std::vector<std::int64_t>{1, 2, 0});
  CHECK(counts.features("q").as_series().to(pluss::codem::ScalarType::Int64).host<std::int64_t>() == std::vector<std::int64_t>{2, 0, 1});
  const auto wide = DataFrame(df.pivot_table("city", "ch", "v"));
  const auto p = wide.features("p");
  const auto q = wide.features("q");
  CHECK(p.as_series().host<double>()[0] == 1.0);
  CHECK(p.as_series().host<double>()[1] == 3.0);
  CHECK(q.as_series().host<double>()[0] == 4.0);
  CHECK(q.as_series().host<double>()[2] == 6.0);
  CHECK(p.notnull().as_series().host<bool>() == std::vector<bool>{true, true, false});
  CHECK(q.notnull().as_series().host<bool>() == std::vector<bool>{true, false, true});
}

TEST_CASE("stack writes one label per cell from the case and the feature, joined by the unit separator", "[stack]") {
  const DataFrame df({{"v", Shelf(pluss::make_series(std::vector<double>{1, 2, 3}))}, {"w", Shelf(pluss::make_series(std::vector<double>{10, 20, 30}))}});
  const auto long_form = df.stack();
  CHECK(long_form.ncases() == 6);
  const auto labels = long_form.labels().values();
  const std::vector<std::string> expected{"0\x1f""v", "1\x1f""v", "2\x1f""v", "0\x1f""w", "1\x1f""w", "2\x1f""w"};
  for (std::size_t i = 0; i < expected.size(); ++i) CHECK(std::string(labels.as_note().at(static_cast<std::int64_t>(i))) == expected[i]);
  CHECK(long_form.features("value").as_series().host<double>() == std::vector<double>{1, 2, 3, 10, 20, 30});
}

TEST_CASE("a grouped time window ends at the latest time of its group, whether or not the anchor is given", "[window][ts]") {
  const std::int64_t day = 86400LL * 1000000000LL;
  std::vector<std::int64_t> when, latest;
  for (std::int64_t i = 1; i <= 8; ++i) {
    when.push_back(i * day);
    latest.push_back((i % 2 != 0 ? 7 : 8) * day);
  }
  const DataFrame df({{"g", Shelf(pluss::make_note(std::vector<std::string>{"a", "b", "a", "b", "a", "b", "a", "b"}))},
                      {"v", Shelf(pluss::make_series(std::vector<double>{1, 2, 3, 4, 5, 6, 7, 8}))}});
  const Shelf axis(pluss::timeline::from_epoch(when));
  const Shelf anchor(pluss::timeline::from_epoch(latest));
  const auto group = pluss::table::TsGroup(df.features("g"));
  const auto read = [](const DataFrame& d, const char* name) { return d.features(name).as_series().to(pluss::codem::ScalarType::Float64).host<double>(); };
  const auto fast = df.ts(pluss::table::TsOptions{.axis = axis, .group = group}).window("4D");
  const auto given = df.ts(pluss::table::TsOptions{.axis = axis, .group = group, .anchor = anchor}).window("4D");
  CHECK(read(fast.sum("v"), "sum_v") == std::vector<double>{12, 14});
  CHECK(read(given.sum("v"), "sum_v") == std::vector<double>{12, 14});
  CHECK(read(fast.mean("v"), "mean_v") == std::vector<double>{6, 7});
  CHECK(read(given.mean("v"), "mean_v") == std::vector<double>{6, 7});
  CHECK(read(fast.count("v"), "count_v") == std::vector<double>{2, 2});
  CHECK(read(fast.min("v"), "min_v") == std::vector<double>{5, 6});
  CHECK(read(fast.max("v"), "max_v") == std::vector<double>{7, 8});
}

TEST_CASE("resampling by mean and by first reads the bins once and gives the same values", "[resample][ts]") {
  const std::int64_t day = 86400LL * 1000000000LL;
  std::vector<std::int64_t> when;
  for (std::int64_t i = 1; i <= 8; ++i) when.push_back(i * day);
  const Shelf axis(pluss::timeline::from_epoch(when));
  const Shelf x(pluss::make_series(std::vector<double>{1, 2, 3, 4, 5, 6, 7, 8}));
  CHECK(x.ts().resample(axis, "2D").mean().as_series().host<double>() == std::vector<double>{1.5, 3.5, 5.5, 7.5});
  CHECK(x.ts().resample(axis, "2D").first().as_series().host<double>() == std::vector<double>{1, 3, 5, 7});
  CHECK(x.ts().resample(axis, "2D").sum().as_series().host<double>() == std::vector<double>{3, 7, 11, 15});
  CHECK(x.ts().resample(axis, "2D").count().as_series().to(pluss::codem::ScalarType::Int64).host<std::int64_t>() == std::vector<std::int64_t>{2, 2, 2, 2});
}
