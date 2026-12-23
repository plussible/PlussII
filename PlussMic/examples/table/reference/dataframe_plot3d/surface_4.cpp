#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sparse = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0}))},
      {"y", Shelf(pluss::make_series({1.0, 2.0}))},
      {"z", Shelf(pluss::make_series({5.0, 8.0}))},
  });

  auto chart = sparse.plot3d().surface("x", "y", "z");

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
