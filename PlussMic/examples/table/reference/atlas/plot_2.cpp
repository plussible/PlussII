#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  pluss::table::AtlasPlotOptions options;
  options.depth_compare.statistic = pluss::table::AtlasDepthStatistic::Max;
  const auto figure = data.plot(options).depth_compare();
  figure.save_pdf("max.pdf");
  std::cout << "saved max.pdf\n";
  return 0;
}
