#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.scan(pluss::table::ScanStatistic::Sum).to_string() << "\n";
  std::cout << data.scan(pluss::table::ScanStatistic::Product).to_string() << "\n";
  std::cout << data.scan(pluss::table::ScanStatistic::Minimum).to_string() << "\n";
  std::cout << data.scan(pluss::table::ScanStatistic::Maximum).to_string() << "\n";
  return 0;
}
