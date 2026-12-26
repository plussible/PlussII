#include "05_catalog_ragged_options/chain/chains.h"

#include <map>

namespace chains {

using pluss::kindle::Catalog;
using pluss::kindle::Stream;
using pluss::table::DataFrame;

std::vector<Day> split_days(const DataFrame& options) {
  const auto date = options.features("Date").as_series().items<double>();
  const auto spot = options.features("StockPrice").as_series().items<double>();
  const auto is_call = options.features("isCall").as_series().items<double>();
  const auto strike = options.features("Strike").as_series().items<double>();
  const auto iv = options.features("ImpliedVol").as_series().items<double>();
  std::map<std::int64_t, Day> days;
  for (std::size_t i = 0; i < date.size(); ++i) {
    Day& d = days[static_cast<std::int64_t>(date[i])];
    d.date = static_cast<std::int64_t>(date[i]);
    d.spot = spot[i];
    (is_call[i] != 0.0 ? d.call_strike : d.put_strike).push_back(strike[i]);
    (is_call[i] != 0.0 ? d.call_iv : d.put_iv).push_back(iv[i]);
  }
  std::vector<Day> out;
  for (auto& [key, day] : days) out.push_back(std::move(day));
  return out;
}

Catalog day_catalog(const Day& day) {
  return Catalog(std::vector<std::pair<std::string, Stream>>{
      {"call_strike", Stream(pluss::make_series(day.call_strike))},
      {"call_iv", Stream(pluss::make_series(day.call_iv))},
      {"put_strike", Stream(pluss::make_series(day.put_strike))},
      {"put_iv", Stream(pluss::make_series(day.put_iv))}});
}

}  // namespace chains
