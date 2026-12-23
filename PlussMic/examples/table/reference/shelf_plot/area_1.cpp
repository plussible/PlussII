#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amount = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  amount = amount.name("amount");

  auto chart = amount.plot().area();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
