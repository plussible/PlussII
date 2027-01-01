#pragma once

// Seasonal parts and forecasts of one numeric column of a table with one row per period, as plain values with no drawing.
// The editor offers them as operations; a program can call them on any table. The estimation is the statistics library's:
// the classical seasonal decomposition and the seasonal ARIMA fit with its prediction band. Nothing here estimates anything itself.
// The rows must be in date order with no missing value in the date or in the numbers.

#include <table/DataFrame.h>
#include <pluss/subsp/stats/ts.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace pluss::bi::editor::forecast {

using Frame = pluss::table::DataFrame;
namespace ts = pluss::subsp::stats::ts;

// The step of a period of each frequency, as a count and a calendar unit the date shift understands.
struct Step {
  std::int64_t count;
  const char* unit;
};
inline constexpr std::array frequencies{"Day", "Week", "Month", "Quarter", "Year"};
inline Step step_of(std::string_view frequency) {
  if (frequency == "Day") return {1, "days"};
  if (frequency == "Week") return {7, "days"};
  if (frequency == "Month") return {1, "months"};
  if (frequency == "Quarter") return {3, "months"};
  if (frequency == "Year") return {1, "years"};
  throw pluss::Error("Choose Day, Week, Month, Quarter or Year as the frequency");
}

struct Spec {
  std::string date, value;
  std::string frequency = "Month";
  std::int64_t season = 12;     // periods in one season; 0 for no seasonal part
  std::int64_t ahead = 3;       // periods to forecast
  double level = 0.95;          // confidence level of the band
  std::int64_t p = 1, d = 1, q = 1;   // regular orders
  std::int64_t seasonal_d = 1, seasonal_q = 1;   // seasonal orders
};

namespace detail {

inline std::vector<double> values_of(const Frame& frame, const std::string& column) {
  if (frame.features(column).kind() != pluss::table::ShelfKind::Series)
    throw pluss::Error("Column " + column + " is not numeric");
  if (frame.features(column).nnull() > 0) throw pluss::Error("Column " + column + " has missing values. Fill or remove them first");
  const auto values = frame.features(column).as_series().to(pluss::ScalarType::Float64).items<double>();
  for (const double value : values)
    if (!std::isfinite(value)) throw pluss::Error("Column " + column + " has NaN or infinite values. Fix them first");
  return values;
}

inline void check_dates(const Frame& frame, const std::string& column) {
  if (frame.features(column).kind() != pluss::table::ShelfKind::Timeline) throw pluss::Error("Column " + column + " is not a date");
  if (frame.features(column).nnull() > 0) throw pluss::Error("Column " + column + " has missing dates");
  const auto epoch = frame.features(column).tl().epoch().as_series().to(pluss::ScalarType::Float64).items<double>();
  for (std::size_t i = 1; i < epoch.size(); ++i)
    if (!(epoch[i] > epoch[i - 1])) throw pluss::Error("The rows must be in date order with one row per period. Sort by " + column + " and group the periods first");
}

// A column of numbers where a period with no value is missing (null), so a table shows it blank and a chart skips it.
inline pluss::table::Shelf numbers(const std::vector<double>& values) {
  std::vector<bool> present(values.size());
  for (std::size_t i = 0; i < values.size(); ++i) present[i] = std::isfinite(values[i]);
  const auto count = static_cast<std::int64_t>(values.size());
  return pluss::table::Shelf(pluss::make_series(values, {count}), pluss::make_series(present, {count}));
}

}  // namespace detail

// The table with the trend, the seasonal part and the rest of one column added, named from the given prefix.
inline Frame decompose(const Frame& frame, const std::string& column, std::int64_t season, bool multiplicative, const std::string& prefix) {
  const auto values = detail::values_of(frame, column);
  ts::DecomposeOptions options;
  options.model = multiplicative ? ts::DecomposeModel::Multiplicative : ts::DecomposeModel::Additive;
  const auto parts = ts::decompose(pluss::make_series(values, {static_cast<std::int64_t>(values.size())}), season, options);
  const auto host = [](const pluss::Series& part) { return part.to(pluss::ScalarType::Float64).items<double>(); };
  return frame.assign(prefix + " trend", detail::numbers(host(parts.trend)))
      .assign(prefix + " seasonal", detail::numbers(host(parts.seasonal)))
      .assign(prefix + " residual", detail::numbers(host(parts.residual)));
}

// The column and the periods after it: one row per period with the date, the actual value (missing after the last
// period), the forecast, and its lower and upper bounds (all missing before the last period, where the forecast
// starts from the last actual value so the lines join).
inline Frame extend(const Frame& frame, const Spec& spec) {
  if (spec.ahead < 1) throw pluss::Error("Forecast at least one period ahead");
  if (!(spec.level > 0.0 && spec.level < 1.0)) throw pluss::Error("The confidence level must be between 0 and 1");
  detail::check_dates(frame, spec.date);
  const auto actual = detail::values_of(frame, spec.value);
  const auto step = step_of(spec.frequency);
  const auto rows = static_cast<std::int64_t>(actual.size());

  ts::SarimaOptions options;
  options.p = spec.p;
  options.d = spec.d;
  options.q = spec.q;
  options.s = spec.season;
  if (spec.season > 0) {
    options.D = spec.seasonal_d;
    options.Q = spec.seasonal_q;
  }
  options.demean = spec.d + options.D == 0;
  if (rows < std::max<std::int64_t>(2 * spec.season, 12))
    throw pluss::Error("The column has " + std::to_string(rows) + " rows. Forecasting needs at least two full seasons, and 12 rows");
  const auto series = pluss::make_series(actual, {rows});
  const auto fit = ts::Sarima::fit_mle(series, options);
  const auto band = fit.interval(spec.ahead, series, spec.level);

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto mean = band.mean.to(pluss::ScalarType::Float64).items<double>();
  const auto lower = band.lower.to(pluss::ScalarType::Float64).items<double>();
  const auto upper = band.upper.to(pluss::ScalarType::Float64).items<double>();

  std::vector<double> value(actual), forecast(static_cast<std::size_t>(rows), nan), low(forecast), high(forecast);
  forecast.back() = low.back() = high.back() = actual.back();
  for (std::int64_t h = 0; h < spec.ahead; ++h) {
    value.push_back(nan);
    forecast.push_back(mean[static_cast<std::size_t>(h)]);
    low.push_back(lower[static_cast<std::size_t>(h)]);
    high.push_back(upper[static_cast<std::size_t>(h)]);
  }

  const auto dates = frame.features(spec.date);
  const auto last = dates.slice(rows - 1, rows);
  auto all = dates;
  for (std::int64_t h = 1; h <= spec.ahead; ++h) all = all.append(last.tl().shift(h * step.count, step.unit));
  return Frame({{spec.date, all},
                {spec.value, detail::numbers(value)},
                {"Forecast", detail::numbers(forecast)},
                {"Lower", detail::numbers(low)},
                {"Upper", detail::numbers(high)}});
}

}  // namespace pluss::bi::editor::forecast
