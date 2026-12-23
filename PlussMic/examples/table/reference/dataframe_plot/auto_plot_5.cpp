#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto budget = DataFrame({
      {"engineering", Shelf(pluss::make_series({40.0, 45.0, 42.0}))},
      {"sales",       Shelf(pluss::make_series({20.0, 22.0, 25.0}))},
  }, Shelf(pluss::make_note({"Q1", "Q2", "Q3"})));

  auto chart = budget.plot().auto_plot();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
