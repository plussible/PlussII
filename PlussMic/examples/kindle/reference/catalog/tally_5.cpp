#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.tally(0, false) << "\n";
  return 0;
}
