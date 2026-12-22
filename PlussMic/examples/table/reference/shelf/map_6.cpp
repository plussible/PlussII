#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.map([](const ShelfValue& v) {
      return ShelfValue(Shelf(pluss::make_series({v.to_dbl() * 2.0})));
    });
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
