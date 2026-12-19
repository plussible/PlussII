#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0, 1.0}), pluss::make_series({true, false, true}))},
  });
  const auto other = Catalog({
      {"x", Stream(pluss::make_series({1.0, 1.0, 0.0}))},
  });
  const auto a = data.gt(0.5);
  const auto b = other.gt(0.5);
  std::cout << a.lxor(b) << "\n";
  return 0;
}
