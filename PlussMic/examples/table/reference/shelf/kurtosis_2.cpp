#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto flat = Shelf(pluss::make_series({5.0, 5.0, 5.0, 5.0}));
  auto out2 = flat.kurtosis();
  std::cout << out2.to_dbl();
  return 0;
}
