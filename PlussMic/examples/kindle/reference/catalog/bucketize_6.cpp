#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({0.0, 5.0, 10.0}))},
  });
  std::cout << data.bucketize("v", {0.0, 5.0, 10.0, 15.0}, {}, true, true) << "\n";
  return 0;
}
