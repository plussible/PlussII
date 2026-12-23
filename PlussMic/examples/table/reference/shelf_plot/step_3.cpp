#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto price = Shelf(pluss::make_series({9.99, 19.99, 39.99, 79.99}));
  auto tier = Shelf(pluss::make_note({"Bronze", "Silver", "Gold", "Platinum"}));
  StepPlotOptions options;
  options.alpha = 0.8;
  options.line_width = 2.0;

  auto chart = price.plot().step(tier, options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
