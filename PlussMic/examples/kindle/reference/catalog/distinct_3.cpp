#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  pluss::kindle::DistinctOptions options;
  options.dropnull = false;
  std::cout << data.distinct(options) << "\n";
  return 0;
}
