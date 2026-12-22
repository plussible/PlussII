#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({100.0, 101.0, 103.0, 102.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({50.0, 51.0, 55.0, 54.0}))}}),
  });
  std::cout << data.ts().rolling(2) << "\n";
  return 0;
}
