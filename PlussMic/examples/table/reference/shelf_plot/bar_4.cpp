#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amount = Shelf(pluss::make_series({320.0, 180.0, 240.0}));
  amount = amount.name("amount");
  Shelf bad;
  try {
    auto chart = bad.plot().bar();
  } catch (const pluss::Error& e) {
    std::cout << "bar: " << e.message() << "\n";
  }
  return 0;
}
