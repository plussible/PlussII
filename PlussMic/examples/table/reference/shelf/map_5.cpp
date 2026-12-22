#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto shelf = Shelf(pluss::make_series({1.0}));
  try {
    std::function<ShelfValue(const ShelfValue&)> empty_fn;
    auto out = shelf.map(empty_fn);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
