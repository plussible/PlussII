#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto amount = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  auto month = Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}));
  AreaPlotOptions options;
  options.alpha = 1.0;
  options.line_width = 2.0;

  auto chart = amount.plot().area(month, options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
