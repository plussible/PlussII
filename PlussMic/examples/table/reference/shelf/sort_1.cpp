#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({30.0, 10.0, 20.0}));

  std::cout << values.sort().asc();
  std::cout << values.sort().desc();
  std::cout << values.sort(false).done();
  return 0;
}
