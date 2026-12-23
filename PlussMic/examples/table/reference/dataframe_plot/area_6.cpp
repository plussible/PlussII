#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  AreaPlotOptions area_options;
  area_options.alpha = 1.0;
  area_options.line_width = 2.0;
  auto sales = DataFrame({
      {"month",  Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"cost",   Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0}))},
  });
  auto chart = sales.plot().area("month", {"amount", "cost"}, area_options);
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
