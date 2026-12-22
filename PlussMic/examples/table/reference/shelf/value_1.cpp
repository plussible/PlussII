#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto single = Shelf(pluss::make_series({42.0}));
  auto boxed = single.value();
  std::cout << boxed.to_dbl();
  return 0;
}
