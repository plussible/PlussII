#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"y", Shelf(pluss::make_series({4.0, 3.0, 2.0}))},
      {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0}))},
  });
  DataFramePlotOptions options;
  options.width = 900.0;

  auto chart = points.plot3d(options).scatter("x", "y", "z");
  std::cout << "panes: " << chart.panes().size() << ", traces in the first: " << chart.panes().front().trace_count() << "\n";
  return 0;
}
