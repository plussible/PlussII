#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto x = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Stream(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  std::cout << "Pearson: " << x.corr(y) << "\n";
  std::cout << "Spearman: " << x.corr(y, pluss::table::ShelfCorrMethod::Spearman) << "\n";
  std::cout << "Kendall: " << x.corr(y, pluss::table::ShelfCorrMethod::KendallTau) << "\n";
  return 0;
}
