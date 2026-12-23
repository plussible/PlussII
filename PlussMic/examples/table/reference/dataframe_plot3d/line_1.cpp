#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({4.0, 3.0, 5.0, 2.0}))},
      {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0, 6.0}))},
  });

  auto chart = points.plot3d().line("x", "y", "z");
  chart.save_svg("path3d.svg");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
