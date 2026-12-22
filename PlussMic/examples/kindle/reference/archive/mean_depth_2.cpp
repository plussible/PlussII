#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0}))}, {"qty", Stream(pluss::make_series({1.0, 1.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({3.0, 4.0, 5.0}))}, {"qty", Stream(pluss::make_series({2.0, 2.0, 2.0}))}}),
  });
  std::cout << data.mean_depth() << "\n";
  return 0;
}
