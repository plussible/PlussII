#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({false, true, false, true}))},
  });
  std::cout << data.ffill() << "\n";
  return 0;
}
