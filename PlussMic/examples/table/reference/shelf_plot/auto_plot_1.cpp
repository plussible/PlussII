#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto revenue = Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))
                     .label().set(Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"})));

  auto chart = revenue.plot().auto_plot();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
