#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 130.0}));
  revenue = revenue.name("revenue");
  Shelf bad;
  try {
    auto chart = bad.plot().brief();
  } catch (const pluss::Error& e) {
    std::cout << "brief: " << e.message() << "\n";
  }
  return 0;
}
