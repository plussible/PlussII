#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
      {"c", Slot(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
  });
  pluss::table::StatisticOptions options;
  options.min_count = 6;
  std::cout << data.covar(options) << "\n";
  return 0;
}
