#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto grouped = DataFrame({
      {"section", Shelf(pluss::make_note({"A", "A", "A", "B", "B", "B"}))},
      {"score",   Shelf(pluss::make_series({71.0, 88.0, 79.0, 95.0, 60.0, 82.0}))},
  });
  ViolinPlotOptions half_options;
  half_options.side = pluss::pl::ViolinSide::Right;
  half_options.bw_adjust = 0.8;

  auto chart = grouped.plot().violin("score", "section", half_options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
