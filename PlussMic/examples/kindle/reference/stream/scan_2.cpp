#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << gaps.scan(pluss::table::ScanStatistic::Sum).to_string() << "\n";
  std::cout << gaps.scan(pluss::table::ScanStatistic::Sum, false).to_string() << "\n";
  return 0;
}
