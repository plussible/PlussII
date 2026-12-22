#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"depth_m", Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0}))},
      {"hour",    Shelf(pluss::make_series({0.0, 12.0, 0.0, 12.0}))},
      {"temp_c",  Shelf(pluss::make_series({18.0, 20.0, 15.0, 16.5}))},
  });

  auto surface_chart = readings.plot3d().surface("hour", "depth_m", "temp_c");
  surface_chart.save_svg("temp_surface.svg");
  std::cout << "panes: " << surface_chart.panes().size() << ", traces in the first: " << surface_chart.panes().front().trace_count() << "\n";
  return 0;
}
