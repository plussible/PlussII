#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  for (const auto statistic : {pluss::table::ScanStatistic::Sum, pluss::table::ScanStatistic::Maximum}) {
    std::cout << data.scan(statistic);
  }
  return 0;
}
