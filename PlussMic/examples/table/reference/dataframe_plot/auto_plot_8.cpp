#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto metrics = DataFrame({
      {"m1", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"m2", Shelf(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
      {"m3", Shelf(pluss::make_series({2.0, 2.0, 3.0, 3.0, 4.0}))},
      {"m4", Shelf(pluss::make_series({-1.0, 0.0, 1.0, 0.0, -1.0}))},
      {"m5", Shelf(pluss::make_series({10.0, 12.0, 9.0, 14.0, 11.0}))},
  });

  auto chart = metrics.plot().auto_plot();

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
