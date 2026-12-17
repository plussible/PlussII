#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({5.0, 3.0, 2.0}));
  const auto labels = Stream(pluss::make_note({"fig", "pear", "plum"}));
  pluss::table::PiePlotOptions options;
  options.show_percent = false;
  options.show_value = true;
  options.precision = 2;
  options.separator = ": ";
  data.plot().pie(labels, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
