#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  for (const auto statistic : {pluss::table::ScanStatistic::Sum, pluss::table::ScanStatistic::Maximum}) {
    std::cout << data.scan(statistic).to_string() << "\n";
  }
  return 0;
}
