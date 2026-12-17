#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto x = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << "ddof 0: " << x.covar(y, options).to_dbl() << "\n";
  options.min_count = 6;
  const auto short_of_pairs = x.covar(y, options);
  std::cout << "6 asked: " << (short_of_pairs.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
