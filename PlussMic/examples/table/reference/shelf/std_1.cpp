#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}));
  auto out = values.std();
  std::cout << out.to_dbl();
  return 0;
}
