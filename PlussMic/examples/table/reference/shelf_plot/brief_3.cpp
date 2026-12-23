#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 130.0}));
  BriefPlotOptions options;
  options.title = "Revenue";
  options.transpose = true;

  auto chart = revenue.plot().brief(options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
