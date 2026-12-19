#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1234.0, 1250.0, 99.0}))},
  });
  std::cout << data.round(-2) << "\n";
  return 0;
}
