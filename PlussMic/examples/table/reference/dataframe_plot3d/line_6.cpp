#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"measured_at", Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"}))},
      {"depth_m",     Shelf(pluss::make_series({10.0, 12.0, 9.0}))},
      {"temp_c",      Shelf(pluss::make_series({18.0, 17.5, 19.0}))},
  });

  auto chart = readings.plot3d().line("measured_at", "depth_m", "temp_c");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
