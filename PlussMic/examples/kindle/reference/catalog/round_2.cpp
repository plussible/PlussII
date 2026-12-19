#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.2345, 2.5555, -3.14159}))},
  });
  std::cout << data.round(2) << "\n";
  return 0;
}
