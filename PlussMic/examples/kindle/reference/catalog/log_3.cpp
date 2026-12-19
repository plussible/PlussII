#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.718281828459045, 10.0, 100.0}))},
      {"b", Stream(pluss::make_series({100.0, 10.0, 2.718281828459045, 1.0}))},
  });
  std::cout << data.log() << "\n";
  return 0;
}
