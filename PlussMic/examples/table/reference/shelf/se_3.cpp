#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto small = Shelf(pluss::make_series({10.0, 20.0}));
  auto out3 = small.se(ErrorTarget::Mean, StatisticOptions{.ddof = 1, .min_count = 5});
  std::cout << out3.shelf().notnull().as_series().host<bool>()[0];
  return 0;
}
