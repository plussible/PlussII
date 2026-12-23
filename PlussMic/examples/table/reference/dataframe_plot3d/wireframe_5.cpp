#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto repeated = DataFrame({
      {"depth_m", Shelf(pluss::make_series({10.0, 10.0, 10.0, 10.0, 20.0, 20.0, 20.0, 20.0}))},
      {"hour",    Shelf(pluss::make_series({0.0, 0.0, 12.0, 12.0, 0.0, 0.0, 12.0, 12.0}))},
      {"temp_c",  Shelf(pluss::make_series({18.0, 20.0, 15.0, 19.0, 14.0, 15.0, 11.0, 13.0}))},
  });

  auto chart = repeated.plot3d().wireframe("hour", "depth_m", "temp_c", DataFrame::GroupOp::Var);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
