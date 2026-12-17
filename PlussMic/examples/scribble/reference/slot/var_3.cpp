#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << "ddof 0: " << data.var(options).to_dbl() << "\n";
  options.min_count = 10;
  const auto short_of_values = data.var(options);
  std::cout << "fewer than 10 values: " << (short_of_values.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
