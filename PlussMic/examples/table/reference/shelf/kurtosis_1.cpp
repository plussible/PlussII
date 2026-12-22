#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({1.0, 2.0, 2.0, 3.0, 10.0}));
  auto out = values.kurtosis();
  std::cout << out.to_dbl();
  return 0;
}
