#include <pluss/pluss.h>

#include <cmath>
#include <iostream>
#include <vector>

int main() {
  using namespace pluss::table;
  std::vector<double> xs, ys;
  for (int i = 0; i < 200; ++i) {
    xs.push_back(std::sin(static_cast<double>(i) * 0.1) * 5.0);
    ys.push_back(std::cos(static_cast<double>(i) * 0.13) * 5.0);
  }
  Hist3DPlotOptions coarse;
  coarse.bins_x = 10;
  coarse.bins_y = 10;
  coarse.smooth = true;
  coarse.smooth_passes = 2;
  auto samples = DataFrame({
      {"a", Shelf(pluss::make_series(xs))},
      {"b", Shelf(pluss::make_series(ys))},
  });
  Hist3DPlotOptions surface_render;
  surface_render.as_surface = true;

  auto chart = samples.plot3d().hist("a", "b", surface_render);
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
