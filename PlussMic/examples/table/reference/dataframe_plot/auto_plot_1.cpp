#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto monthly = DataFrame({
      {"revenue", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
  }, Shelf(pluss::make_note({"Jan", "Feb", "Mar", "Apr"})));

  auto chart = monthly.plot().auto_plot();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
