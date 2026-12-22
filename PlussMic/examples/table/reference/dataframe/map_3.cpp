#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = DataFrame({
      {"w", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  auto doubled = words.map([](const ShelfValue& v) { return ShelfValue(Shelf(pluss::make_series({v.to_dbl() * 2.0}))); });
  std::cout << doubled << "\n";
  return 0;
}
