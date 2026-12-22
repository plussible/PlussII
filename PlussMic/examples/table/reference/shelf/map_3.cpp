#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({1.0, 2.0, 3.0}),
      pluss::make_series(std::vector<bool>{true, false, true}));  // row 1 is NULL

  auto out = readings.map([](const ShelfValue& v) {
    return ShelfValue(Shelf(pluss::make_series({v.to_dbl() + 100.0})));
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
