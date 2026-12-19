#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({-3.0, 1.5, -0.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.abs() << "\n";
  return 0;
}
