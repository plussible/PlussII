#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amount = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  amount = amount.name("amount");
  Shelf bad;
  try {
    auto chart = bad.plot().area();
  } catch (const pluss::Error& e) {
    std::cout << "area: " << e.message() << "\n";
  }
  return 0;
}
