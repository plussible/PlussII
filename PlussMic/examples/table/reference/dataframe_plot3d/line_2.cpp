#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto points = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({4.0, 3.0, 5.0, 2.0}))},
      {"z", Shelf(pluss::make_series({2.0, 5.0, 4.0, 6.0}))},
  });
  Line3DPlotOptions options;
  options.scene.preset = pluss::pl::flash::ScenePreset3D::Presentation;

  auto chart = points.plot3d().line("x", "y", "z", options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
