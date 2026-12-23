#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  BoxPlotOptions options;
  options.alpha = 0.8;
  options.line_width = 1.6;

  auto chart = midterm.plot().box(options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
