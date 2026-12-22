#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto small = Shelf(pluss::make_series({1.0, 2.0}));
  auto small_other = Shelf(pluss::make_series({3.0, 4.0}));
  auto out3 = small.covar(small_other, StatisticOptions{.ddof = 1, .min_count = 5});
  std::cout << out3.shelf().notnull().as_series().host<bool>()[0];
  return 0;
}
