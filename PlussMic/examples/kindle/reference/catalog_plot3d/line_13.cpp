#include <pluss/pluss.h>

#include <iostream>
#include <pluss/pl.h>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const pluss::table::Shelf labels(pluss::make_note({"p", "q", "r", "s"}));
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0})).with_label(labels)},
      {"y", Stream(pluss::make_series({2.0, 1.0, 4.0, 3.0})).with_label(labels)},
      {"z", Stream(pluss::make_series({1.0, 4.0, 2.0, 6.0})).with_label(labels)},
  });
  pluss::kindle::CatalogLine3DPlotOptions options;
  options.align = pluss::table::XYAlignMode::Inner;
  options.align_by = pluss::table::XYAlignBy::Label;
  data.plot3d().line("x", "y", "z", options).save_pdf("chart.pdf");
  std::cout << "saved chart.pdf\n";
  return 0;
}
