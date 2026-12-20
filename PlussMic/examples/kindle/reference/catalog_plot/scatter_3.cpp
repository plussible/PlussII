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
  pluss::table::ScatterPlotOptions options;
  options.fit_line = true;
  options.fit_order = 2;
  options.fit_ci = true;
  options.fit_confidence_level = 0.9;
  options.alpha = 0.7;
  data.plot().scatter("a", "b", std::nullopt, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
