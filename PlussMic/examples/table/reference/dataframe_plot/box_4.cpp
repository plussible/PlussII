#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"midterm", Shelf(pluss::make_series({71.0, 82.0, 93.0, 65.0, 88.0}))},
      {"final",   Shelf(pluss::make_series({75.0, 85.0, 91.0, 60.0, 92.0}))},
      {"cohort",  Shelf(pluss::make_note({"Morning", "Evening", "Morning", "Evening", "Morning"}))},
  });
  BoxPlotOptions box_options;
  box_options.alpha = 0.8;
  box_options.line_width = 1.6;

  auto chart = scores.plot().box({"midterm", "final"}, box_options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
