#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))}}),
      Catalog({{"price", Stream(pluss::make_series({4.0, 5.0, 6.0}))}}),
  });
  std::cout << data.mean_depth() << "\n";
  pluss::kindle::ArchiveDepthReduceOptions options;
  options.entries.skipnull = false;
  std::cout << data.mean_depth(options) << "\n";
  return 0;
}
