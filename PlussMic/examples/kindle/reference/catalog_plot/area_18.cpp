#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"a", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0, 9.0}))},
      {"b", Stream(pluss::make_series({2.0, 7.0, 1.0, 8.0}))},
  });
  pluss::kindle::CatalogAreaPlotOptions options;
  options.align.mode = pluss::table::XYAlignMode::Inner;
  options.align.align_by = pluss::table::XYAlignBy::Pos;
  data.plot().area("x", {"a", "b"}, options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
