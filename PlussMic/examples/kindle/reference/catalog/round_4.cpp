#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.26, 2.0, 3.14}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.round(1) << "\n";
  return 0;
}
