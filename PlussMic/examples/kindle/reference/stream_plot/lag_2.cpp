#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::LagPlotOptions options;
  options.lag = 2;
  options.max_points = 100;
  options.marker_area = 40.0;
  options.trace_width = 1.5F;
  data.plot().lag(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
