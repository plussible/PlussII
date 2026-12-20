#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.query([](const Catalog& c) {
      return (c.get("v")->to_shelf().as_series() > 4.0).logical_and(c.get("w")->to_shelf().as_series() < 8.0);
    }) << "\n";
  return 0;
}
