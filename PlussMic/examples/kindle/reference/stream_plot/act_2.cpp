#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::ActPlotOptions options;
  options.max_lag = 4;
  options.show_confidence_band = false;
  options.confidence_level = 0.99;
  options.trace_width = 2.0F;
  data.plot().act(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
