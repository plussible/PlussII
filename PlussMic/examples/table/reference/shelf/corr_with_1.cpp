#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto other = Shelf(pluss::make_series({10.0, 10.0, 35.0, 45.0}));
  auto out = scores.corr_with(other, ShelfCorrMethod::Pearson, 1);
  std::cout << out.to_dbl();
  return 0;
}
