#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"y", Stream(pluss::make_series({2.0, 4.0, 5.0}))},
  });
  std::cout << data.covar() << "\n";
  return 0;
}
