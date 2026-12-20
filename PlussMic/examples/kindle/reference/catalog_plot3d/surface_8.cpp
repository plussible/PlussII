#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 2.0, 2.0, 2.0}))},
      {"y", Stream(pluss::make_series({0.0, 1.0, 2.0, 0.0, 1.0, 2.0, 0.0, 1.0, 2.0}))},
      {"z", Stream(pluss::make_series({0.0, 1.0, 4.0, 1.0, 2.0, 5.0, 4.0, 5.0, 8.0}))},
  });
  pluss::kindle::CatalogSurface3DPlotOptions options;
  options.surface.trace.shade = pluss::pl::ShadeMode::Smooth;
  options.surface.trace.lighting = pluss::pl::LightingMode::Gouraud;
  options.surface.trace.material = pluss::pl::MaterialProfile::Shiny;
  options.surface.trace.line_width = 2.0F;
  options.surface.trace.transparent = true;
  data.plot3d().surface("x", "y", "z", pluss::table::GroupOp::Mean, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
