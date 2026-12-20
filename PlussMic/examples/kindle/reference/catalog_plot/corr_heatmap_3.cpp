#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0, 8.0, 1.0, 8.0}))},
  });
  const std::vector<std::string_view> ys = {"a", "b"};
  pluss::kindle::CatalogCorrHeatmapPlotOptions options;
  options.heatmap.annotate_levels = false;
  options.heatmap.scale_guide = false;
  options.heatmap.borderless = true;
  data.plot().corr_heatmap(ys, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
