#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({1.0, 9.0, 5.0}));
  auto out = scores.median();
  std::cout << out.to_dbl();
  return 0;
}
