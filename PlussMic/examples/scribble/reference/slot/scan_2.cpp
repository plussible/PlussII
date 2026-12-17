#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << gaps.scan(pluss::table::ScanStatistic::Sum);
  std::cout << gaps.scan(pluss::table::ScanStatistic::Sum, false);
  return 0;
}
