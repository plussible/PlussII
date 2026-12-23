#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto price = Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}));
  price = price.name("price");
  Shelf bad;
  try {
    auto chart = bad.plot().step();
  } catch (const pluss::Error& e) {
    std::cout << "step: " << e.message() << "\n";
  }
  return 0;
}
