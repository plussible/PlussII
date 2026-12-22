#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  using namespace pluss::table;

  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"y", Shelf(pluss::make_series({4.0, 3.0, 2.0}))},
      {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0}))},
  });

  auto chart = points.plot3d().scatter("x", "y", "z");
  chart.save_png("points_3d.png");
  std::cout << "panes: " << chart.panes().size() << ", traces in the first: " << chart.panes().front().trace_count() << "\n";
  return 0;
}
