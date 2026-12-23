#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto budget = DataFrame({
      {"category", Shelf(pluss::make_note({"Engineering", "Sales", "Support", "Marketing"}))},
      {"spend",    Shelf(pluss::make_series({420.0, 180.0, 90.0, 130.0}))},
  });
  PiePlotOptions bare_options;
  bare_options.show_label = false;
  bare_options.show_percent = false;

  auto chart = budget.plot().pie("spend", "category", bare_options);
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
