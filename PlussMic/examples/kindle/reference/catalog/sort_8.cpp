#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({3.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"y", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << data.sort(true, false).by("x").yield() << "\n";
  return 0;
}
