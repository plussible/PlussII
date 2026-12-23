#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto breakdown = DataFrame({
      {"city",         Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"sales",        Shelf(pluss::make_series({320.0, 180.0, 240.0}))},
      {"returns_cost", Shelf(pluss::make_series({15.0, 8.0, 20.0}))},
  });
  BarStackedPlotOptions stacked_options;
  stacked_options.alpha = 1.0;
  stacked_options.line_width = 1.2;

  auto chart = breakdown.plot().bar_stacked("city", {"sales", "returns_cost"}, stacked_options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
