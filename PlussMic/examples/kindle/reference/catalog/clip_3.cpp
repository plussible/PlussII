#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 50.0, 9.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.clip(2.0, 8.0) << "\n";
  return 0;
}
