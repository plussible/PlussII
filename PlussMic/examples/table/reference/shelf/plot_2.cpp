#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  DataFramePlotOptions options;
  options.width = 900.0;
  options.height = 500.0;

  auto accessor = revenue.plot(options);
  auto chart = accessor.line();
  chart.save_png("revenue_wide.png");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
