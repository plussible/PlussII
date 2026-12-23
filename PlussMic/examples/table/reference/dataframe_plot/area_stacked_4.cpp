#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto breakdown = DataFrame({
      {"month",        Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"sales",        Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"returns_cost", Shelf(pluss::make_series({8.0, 5.0, 12.0, 6.0}))},
  });
  AreaStackedPlotOptions stacked_options;
  stacked_options.alpha = 0.95;
  stacked_options.line_width = 1.5;

  auto chart = breakdown.plot().area_stacked("month", {"sales", "returns_cost"}, stacked_options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
