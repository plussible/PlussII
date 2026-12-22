#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({3.0, 4.0}))}, {"qty", Stream(pluss::make_series({2.0, 2.0}))}}),
  });
  pluss::kindle::ArchiveDepthReduceOptions options;
  options.keys = pluss::kindle::Align::Left;
  std::cout << data.mean_depth(options) << "\n";
  options.keys = pluss::kindle::Align::Right;
  std::cout << data.mean_depth(options) << "\n";
  return 0;
}
