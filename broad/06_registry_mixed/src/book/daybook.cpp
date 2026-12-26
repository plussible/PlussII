#include "06_registry_mixed/book/daybook.h"

namespace daybook {

using pluss::scribble::Registry;
using pluss::scribble::Slot;
using pluss::scribble::SlotValue;

Registry from_days(const std::vector<chains::Day>& days, std::size_t first, std::size_t count) {
  std::vector<SlotValue> dates, spots, n_calls, n_puts, mean_ivs, regimes;
  for (std::size_t i = first; i < first + count && i < days.size(); ++i) {
    const auto& d = days[i];
    double sum = 0.0;
    for (double v : d.call_iv) sum += v;
    for (double v : d.put_iv) sum += v;
    const std::size_t n = d.call_iv.size() + d.put_iv.size();
    dates.emplace_back(pluss::make_note({std::to_string(d.date)}));
    spots.emplace_back(pluss::make_series({d.spot}));
    n_calls.emplace_back(pluss::make_series({static_cast<double>(d.call_iv.size())}));
    n_puts.emplace_back(pluss::make_series({static_cast<double>(d.put_iv.size())}));
    if (n == 0) {
      mean_ivs.emplace_back(pluss::series::null);
      regimes.emplace_back(pluss::series::null);
    } else {
      const double mean = sum / static_cast<double>(n);
      mean_ivs.emplace_back(pluss::make_series({mean}));
      regimes.emplace_back(pluss::make_note({mean > 0.2 ? "stressed" : "calm"}));
    }
  }
  return Registry({{"date", Slot(dates)}, {"spot", Slot(spots)}, {"n_calls", Slot(n_calls)}, {"n_puts", Slot(n_puts)},
                   {"mean_iv", Slot(mean_ivs)}, {"regime", Slot(regimes)}});
}

Registry day_quotes(const chains::Day& day) {
  std::vector<SlotValue> calls, puts, tags;
  for (double v : day.call_iv) calls.emplace_back(pluss::make_series({v}));
  for (double v : day.put_iv) puts.emplace_back(pluss::make_series({v}));
  tags.emplace_back(pluss::make_note({"open"}));
  tags.emplace_back(pluss::series::null);
  tags.emplace_back(pluss::make_note({"close"}));
  return Registry({{"call_iv", Slot(calls)}, {"put_iv", Slot(puts)}, {"tag", Slot(tags)}});
}

}  // namespace daybook
