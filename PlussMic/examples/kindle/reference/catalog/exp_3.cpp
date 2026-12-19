#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({0.0, 1.0, 2.0, -1.0}))},
      {"b", Stream(pluss::make_series({-1.0, 2.0, 1.0, 0.0}))},
  });
  std::cout << data.exp() << "\n";
  return 0;
}
