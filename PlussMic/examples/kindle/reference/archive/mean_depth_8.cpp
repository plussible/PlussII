#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"x", "y"})))}}),
      Catalog({{"price", Stream(pluss::make_series({20.0, 10.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"y", "x"})))}}),
  });
  pluss::kindle::ArchiveDepthReduceOptions options;
  options.matching = pluss::kindle::ArchiveDepthMatching::Label;
  std::cout << data.mean_depth(options) << "\n";
  return 0;
}
