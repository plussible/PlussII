#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.718281828459045, 10.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.log() << "\n";
  return 0;
}
