#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::ViolinPlotOptions options;
  options.width = 0.5;
  options.bw_adjust = 0.5;
  options.cut = 0.0;
  options.scale = pluss::pl::ViolinScale::Width;
  options.inner = pluss::pl::ViolinInner::Quartile;
  options.alpha = 0.6;
  options.line_width = 2.0;
  data.plot().violin(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
