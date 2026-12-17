#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0, 2.0, 6.0}));
  const auto group = Stream(pluss::make_note({"a", "a", "a", "a", "b", "b", "b", "b"}));
  pluss::table::ViolinPlotOptions options;
  options.side = pluss::pl::ViolinSide::Left;
  data.plot().violin(group, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
