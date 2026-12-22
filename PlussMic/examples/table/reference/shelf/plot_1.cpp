#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  revenue = revenue.name("revenue");

  auto chart = revenue.plot().line();
  chart.save_svg("revenue_line.svg");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
