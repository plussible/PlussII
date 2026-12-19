#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::CatalogReduceOptions options;
  options.axis = pluss::kindle::Axis::Key;
  options.align = pluss::kindle::Align::Strict;
  try {
    std::cout << data.mean(options) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mean: " << e.message() << "\n";
  }
  return 0;
}
