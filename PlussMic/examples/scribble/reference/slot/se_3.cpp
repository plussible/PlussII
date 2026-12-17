#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto one = Slot(pluss::make_series({2.0}));
  std::cout << "with gaps: " << gaps.se().to_dbl() << "\n";
  std::cout << "one value: " << one.se().to_dbl() << "\n";
  pluss::table::StatisticOptions options;
  options.min_count = 2;
  const auto result = one.se(pluss::table::ErrorTarget::Mean, options);
  std::cout << "two values wanted: " << (result.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
