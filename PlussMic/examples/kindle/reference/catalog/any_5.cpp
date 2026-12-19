#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto base = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0, 1.0}), pluss::make_series({true, false, true}))},
  });
  const auto data = base.gt(0.5);
  std::cout << data.any(pluss::kindle::Axis::Key, false) << "\n";
  return 0;
}
