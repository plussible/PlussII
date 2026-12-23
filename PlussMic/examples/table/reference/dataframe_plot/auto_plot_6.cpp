#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  std::vector<double> eng(20, 40.0), sales(20, 20.0);
  auto wide_budget = DataFrame({
      {"engineering", Shelf(pluss::make_series(eng))},
      {"sales",       Shelf(pluss::make_series(sales))},
  }, Shelf(pluss::make_note(std::vector<std::string>(20, "Q"))));

  auto chart = wide_budget.plot().auto_plot();
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
