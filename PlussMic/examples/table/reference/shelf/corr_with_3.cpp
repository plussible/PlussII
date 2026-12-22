#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto constant = Shelf(pluss::make_series({5.0, 5.0, 5.0}));
  auto varying = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto out3 = constant.corr_with(varying, ShelfCorrMethod::Pearson, 1);
  std::cout << out3.shelf().notnull().as_series().host<bool>()[0];
  return 0;
}
