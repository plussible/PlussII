#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({1.0, std::nan(""), 3.0}));
  std::cout << readings.isnull() << "\n";
  std::cout << readings.isnan();
  return 0;
}
