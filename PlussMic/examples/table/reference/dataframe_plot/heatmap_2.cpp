#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"temp_c",     Shelf(pluss::make_series({18.0, 21.0, 25.0, 19.0}))},
      {"humidity_%", Shelf(pluss::make_series({60.0, 55.0, 40.0, 65.0}))},
  }, Shelf(pluss::make_note({"Mon", "Tue", "Wed", "Thu"})));
  HeatmapPlotOptions options;
  options.annotate_levels = true;

  auto chart = readings.plot().heatmap({"temp_c", "humidity_%"}, options);

  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
