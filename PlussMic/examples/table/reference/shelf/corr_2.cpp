#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto x = Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  auto y = Shelf(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0})); // y = x^2

  auto pearson = x.corr(y, ShelfCorrMethod::Pearson);
  auto spearman = x.corr(y, ShelfCorrMethod::Spearman);
  std::cout << "pearson: " << pearson << ", spearman: " << spearman;
  return 0;
}
