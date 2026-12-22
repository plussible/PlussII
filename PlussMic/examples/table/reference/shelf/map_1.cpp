#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  auto out = scores.map([](const ShelfValue& v) {
    return ShelfValue(Shelf(pluss::make_series({v.to_dbl() * 2.0})));
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
