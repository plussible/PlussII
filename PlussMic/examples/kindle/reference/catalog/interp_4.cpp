#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({9.0, 2.0, 9.0, 4.0, 9.0}), pluss::make_series({false, true, false, true, false}))},
  });
  std::cout << data.interp() << "\n";
  return 0;
}
