#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::BootstrapPlotOptions options;
  options.samples = 100;
  options.sample_size = 5;
  options.seed = 11;
  options.bins = 10;
  options.statistic = pluss::table::BootstrapStatistic::Median;
  options.trace_width = 1.5F;
  data.plot().bootstrap(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
