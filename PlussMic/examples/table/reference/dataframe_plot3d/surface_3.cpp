#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = DataFrame({
      {"site",   Shelf(pluss::make_note({"north", "north", "south", "south"}))},
      {"depth_m", Shelf(pluss::make_series({10.0, 20.0, 10.0, 20.0}))},
      {"temp_c",  Shelf(pluss::make_series({18.0, 15.0, 19.0, 16.0}))},
  });

  auto chart = tagged.plot3d().surface("site", "depth_m", "temp_c");
  chart.save_pdf("site_surface.pdf");
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
