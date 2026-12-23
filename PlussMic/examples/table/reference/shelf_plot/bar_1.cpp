#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amount = Shelf(pluss::make_series({320.0, 180.0, 240.0}));
  amount = amount.name("amount");

  auto chart = amount.plot().bar();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
