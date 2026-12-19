#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"b", Stream(pluss::make_series({2.0, 2.0}))},
  });
  std::cout << data.cumprod() << "\n";
  return 0;
}
