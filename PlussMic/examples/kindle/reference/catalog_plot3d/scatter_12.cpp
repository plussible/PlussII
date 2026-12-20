#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0, 6.0, 5.0}))},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0, 3.0, 8.0}))},
      {"size", Stream(pluss::make_series({5.0, 10.0, 15.0, 20.0, 25.0, 30.0}))},
      {"heat", Stream(pluss::make_series({0.1, 0.4, 0.2, 0.9, 0.5, 0.7}))},
  });
  const std::vector<std::pair<std::string, pluss::pl::flash::TracePreset3D>> shapes = {{"path", pluss::pl::flash::TracePreset3D::Path}, {"cloud", pluss::pl::flash::TracePreset3D::Cloud}, {"surface", pluss::pl::flash::TracePreset3D::Surface}, {"wireframe", pluss::pl::flash::TracePreset3D::Wireframe}, {"spire", pluss::pl::flash::TracePreset3D::Spire}, {"volume", pluss::pl::flash::TracePreset3D::Volume}};
  for (const auto& [name, shape] : shapes) {
    pluss::kindle::CatalogScatter3DPlotOptions options;
    options.scatter.trace.preset = shape;
    data.plot3d().scatter("x", "y", "z", std::nullopt, std::nullopt, options).save_pdf(name + ".pdf");
    std::cout << "saved " << name << ".pdf\n";
  }
  return 0;
}
