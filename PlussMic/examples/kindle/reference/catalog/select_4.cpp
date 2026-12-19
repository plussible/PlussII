#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto low = Catalog({{"score", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}, {"visits", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))}});
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto flags = pluss::table::Shelf(pluss::make_series({true, false}));
  try {
    std::cout << Catalog::select({flags}, {low}, data) << "\
  ";
  } catch (const pluss::Error& e) {
    std::cout << "select: " << e.message() << "\n";
  }
  return 0;
}
