#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({1.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({3.0}))}}),
  },
      Stream(pluss::make_series({2.0, 1.0, 3.0}), pluss::make_series({true, false, true})));
  std::cout << data.label().sort().label().values() << "\n";
  std::cout << data.label().sort(true, false).label().values() << "\n";
  return 0;
}
