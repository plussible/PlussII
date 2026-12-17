#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << "ddof 0: " << data.std(options).to_dbl() << "\n";
  options.min_count = 10;
  const auto short_of_values = data.std(options);
  std::cout << "fewer than 10 values: " << (short_of_values.stream().nnull() == 1 ? "NULL" : "a value") << "\n";
  return 0;
}
