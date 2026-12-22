#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}, {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"c", Stream(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0, 2.0}))}, {"b", Stream(pluss::make_series({5.0, 5.0, 6.0, 1.0, 4.0}))}, {"c", Stream(pluss::make_series({2.0, 3.0, 5.0, 7.0, 11.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({6.0, 2.0, 8.0, 3.0, 1.0}))}, {"b", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))}, {"c", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))}}),
  });
  pluss::table::AtlasDepthPlotOptions options;
  options.lower = pluss::table::AtlasDepthStatistic::Median;
  options.upper = pluss::table::AtlasDepthStatistic::Max;
  options.show_grid = false;
  options.center_trace_width = 3.0F;
  data.plot().depth("a", options).save_svg("styled.svg");
  std::cout << "saved styled.svg\n";
  return 0;
}
