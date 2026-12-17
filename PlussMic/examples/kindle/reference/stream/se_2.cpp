#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << "ddof 0: " << data.se(pluss::table::ErrorTarget::Mean, options).to_dbl() << "\n";
  return 0;
}
