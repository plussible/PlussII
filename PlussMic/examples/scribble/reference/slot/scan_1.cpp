#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.scan(pluss::table::ScanStatistic::Sum);
  std::cout << data.scan(pluss::table::ScanStatistic::Product);
  std::cout << data.scan(pluss::table::ScanStatistic::Minimum);
  std::cout << data.scan(pluss::table::ScanStatistic::Maximum);
  return 0;
}
