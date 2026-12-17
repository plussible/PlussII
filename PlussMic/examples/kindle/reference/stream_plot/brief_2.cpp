#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  pluss::table::BriefPlotOptions options;
  options.title = "prices";
  options.precision = 2;
  options.include_header = false;
  options.max_cases = 3;
  options.transpose = true;
  options.include_case_index = false;
  data.plot().brief(options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
