#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.rfloordiv(10.0) << "\n";
  return 0;
}
