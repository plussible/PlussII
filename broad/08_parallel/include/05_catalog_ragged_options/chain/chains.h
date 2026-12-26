#pragma once

#include <pluss/pluss.h>

namespace chains {

// One trading day of the option file: the quotes of the calls and of the puts (a different count each day).
struct Day {
  std::int64_t date{0};
  double spot{0.0};
  std::vector<double> call_strike, call_iv, put_strike, put_iv;
};

// Splits options.csv (Date, StockPrice, isCall, Strike, ImpliedVol, ...) into one Day per trading date, in date order.
std::vector<Day> split_days(const pluss::table::DataFrame& options);

// The day as a ragged Catalog: call_strike / call_iv have one length, put_strike / put_iv another.
pluss::kindle::Catalog day_catalog(const Day& day);

}  // namespace chains
