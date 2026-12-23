#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}));
  auto month = Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"}));
  month = month.name("month");

  auto chart = revenue.plot().line(month);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
