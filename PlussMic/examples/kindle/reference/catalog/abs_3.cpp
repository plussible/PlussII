#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({-3.0, 1.5, -0.0, 4.0}))},
      {"b", Stream(pluss::make_series({4.0, -0.0, 1.5, -3.0}))},
  });
  std::cout << data.abs() << "\n";
  return 0;
}
