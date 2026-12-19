#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto zero = Catalog({{"score", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}, {"visits", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}});
  const auto one = Catalog({{"score", Stream(pluss::make_series({1.0, 1.0, 1.0, 1.0}))}, {"visits", Stream(pluss::make_series({1.0, 1.0, 1.0, 1.0}))}});
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto first = pluss::table::Shelf(pluss::make_series({true, false, false, false}));
  const auto second = pluss::table::Shelf(pluss::make_series({true, true, false, false}));
  std::cout << Catalog::select({first, second}, {zero, one}, data) << "\n";
  return 0;
}
