#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({5.0, 5.0}))}}),
  },
      Stream(pluss::make_series({10.0, 20.0, 30.0})));
  const auto other = Stream(pluss::make_series({20.0, 40.0}));
  std::cout << data.label().intersect(other) << "\n";
  return 0;
}
