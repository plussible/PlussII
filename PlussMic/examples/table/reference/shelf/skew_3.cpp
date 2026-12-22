#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto small = Shelf(pluss::make_series({1.0, 2.0}));
  auto out3 = small.skew();
  std::cout << out3.shelf().notnull().as_series().host<bool>()[0];
  return 0;
}
