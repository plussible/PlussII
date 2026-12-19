#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.234, 2.5, 3.5, -1.5}))},
  });
  std::cout << data.round() << "\n";
  return 0;
}
