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
  const std::vector<std::pair<std::string, pluss::pl::flash::ScenePreset3D>> presets = {{"survey", pluss::pl::flash::ScenePreset3D::Survey}, {"presentation", pluss::pl::flash::ScenePreset3D::Presentation}, {"studio", pluss::pl::flash::ScenePreset3D::Studio}, {"topology", pluss::pl::flash::ScenePreset3D::Topology}};
  for (const auto& [name, preset] : presets) {
    pluss::kindle::CatalogScatter3DPlotOptions options;
    options.scatter.scene.preset = preset;
    data.plot3d().scatter("x", "y", "z", std::nullopt, std::nullopt, options).save_pdf(name + ".pdf");
    std::cout << "saved " << name << ".pdf\n";
  }
  return 0;
}
