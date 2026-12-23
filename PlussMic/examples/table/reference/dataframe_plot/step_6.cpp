#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  StepPlotOptions step_options;
  step_options.alpha = 0.8;
  step_options.line_width = 2.0;
  auto rates = DataFrame({
      {"tier",   Shelf(pluss::make_note({"Bronze", "Silver", "Gold", "Platinum"}))},
      {"price",  Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}))},
      {"limit",  Shelf(pluss::make_series({5.0, 25.0, 100.0, 500.0}))},
  });
  auto chart = rates.plot().step("tier", {"price", "limit"}, step_options);
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
