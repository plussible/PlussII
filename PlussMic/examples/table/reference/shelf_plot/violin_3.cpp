#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto score = Shelf(pluss::make_series({71.0, 88.0, 79.0, 95.0, 60.0, 82.0}));
  auto section = Shelf(pluss::make_note({"A", "A", "A", "B", "B", "B"}));
  ViolinPlotOptions options;
  options.side = pluss::pl::ViolinSide::Right;
  options.bw_adjust = 0.8;

  auto chart = score.plot().violin(section, options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
