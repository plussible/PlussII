#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  DensityPlotOptions density_options;
  density_options.points = 200;
  density_options.alpha = 0.7;
  density_options.line_width = 2.0;
  auto exams = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0, 74.0, 90.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0, 78.0, 88.0}))},
  });
  auto chart = exams.plot().density({"midterm", "final"}, density_options);
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
