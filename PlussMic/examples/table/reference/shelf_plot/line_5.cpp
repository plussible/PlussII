#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  revenue = revenue.name("revenue");
  Shelf bad;
  try {
    auto chart = bad.plot().line();
  } catch (const pluss::Error& e) {
    std::cout << "line: " << e.message() << "\n";
  }
  return 0;
}
