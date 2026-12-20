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
  pluss::kindle::CatalogWireframe3DPlotOptions options;
  options.wireframe.trace.shade = pluss::pl::ShadeMode::Smooth;
  options.wireframe.trace.lighting = pluss::pl::LightingMode::Gouraud;
  options.wireframe.trace.material = pluss::pl::MaterialProfile::Shiny;
  options.wireframe.trace.line_width = 2.0F;
  options.wireframe.trace.transparent = true;
  data.plot3d().wireframe("x", "y", "z", pluss::table::GroupOp::Mean, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
