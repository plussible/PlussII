#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores2 = Shelf(pluss::make_series({1.0, 3.0, 5.0, 9.0}));
  auto out2 = scores2.median();
  std::cout << out2.to_dbl();
  return 0;
}
