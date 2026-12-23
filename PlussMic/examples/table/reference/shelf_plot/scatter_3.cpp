#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto midterm = Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}));
  auto final_ = Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}));
  auto cohort = Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}));
  ScatterPlotOptions options;
  options.alpha = 0.6;
  options.line_width = 1.5;

  auto chart = final_.plot().scatter(midterm, cohort, options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
