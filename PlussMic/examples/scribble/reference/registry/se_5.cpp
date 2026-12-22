#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  pluss::table::StatisticOptions options;
  options.min_count = 5;
  std::cout << data.se(pluss::scribble::Axis::State, pluss::table::ErrorTarget::Mean, options) << "\n";
  return 0;
}
