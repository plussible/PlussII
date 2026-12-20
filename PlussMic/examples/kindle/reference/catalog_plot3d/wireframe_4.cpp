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
  const std::vector<std::pair<std::string, pluss::pl::flash::ScenePreset3D>> presets = {{"survey", pluss::pl::flash::ScenePreset3D::Survey}, {"presentation", pluss::pl::flash::ScenePreset3D::Presentation}, {"studio", pluss::pl::flash::ScenePreset3D::Studio}, {"topology", pluss::pl::flash::ScenePreset3D::Topology}};
  for (const auto& [name, preset] : presets) {
    pluss::kindle::CatalogWireframe3DPlotOptions options;
    options.wireframe.scene.preset = preset;
    data.plot3d().wireframe("x", "y", "z", pluss::table::GroupOp::Mean, options).save_pdf(name + ".pdf");
    std::cout << "saved " << name << ".pdf\n";
  }
  return 0;
}
