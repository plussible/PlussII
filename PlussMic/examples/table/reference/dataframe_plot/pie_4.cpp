#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto budget = DataFrame({
      {"category", Shelf(pluss::make_note({"Engineering", "Sales", "Support", "Marketing"}))},
      {"spend",    Shelf(pluss::make_series({420.0, 180.0, 90.0, 130.0}))},
  });
  PiePlotOptions options;
  options.show_value = true;
  options.separator = " — ";
  options.precision = 0;

  auto chart = budget.plot().pie("spend", "category", options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
