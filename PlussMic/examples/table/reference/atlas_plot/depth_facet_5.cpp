#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Shelf(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Shelf(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Shelf(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Shelf(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Shelf(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  const std::vector<std::string_view> features{"a", "b"};
  pluss::table::AtlasDepthFacetPlotOptions options;
  options.grid_gap_x = 40.0;
  options.grid_gap_y = 40.0;
  options.show_grid = false;
  data.plot().depth_facet(features, options).save_svg("gaps.svg");
  std::cout << "saved gaps.svg\n";
  return 0;
}
