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
  const std::vector<std::pair<std::string, pluss::pl::flash::ThemePreset3D>> themes = {{"paper", pluss::pl::flash::ThemePreset3D::Paper}, {"ocean", pluss::pl::flash::ThemePreset3D::Ocean}, {"slate", pluss::pl::flash::ThemePreset3D::Slate}, {"mist", pluss::pl::flash::ThemePreset3D::Mist}};
  for (const auto& [name, theme] : themes) {
    pluss::kindle::CatalogWireframe3DPlotOptions options;
    options.wireframe.scene.theme = theme;
    data.plot3d().wireframe("x", "y", "z", pluss::table::GroupOp::Mean, options).save_pdf(name + ".pdf");
    std::cout << "saved " << name << ".pdf\n";
  }
  return 0;
}
