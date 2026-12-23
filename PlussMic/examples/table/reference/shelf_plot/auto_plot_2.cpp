#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto temperature = Shelf(pluss::make_series({18.0, 19.5, 21.0, 20.5, 22.0}));

  auto chart = temperature.plot().auto_plot();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
