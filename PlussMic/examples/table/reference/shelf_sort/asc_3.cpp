#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({30.0, 10.0, 20.0, 15.0}), pluss::make_series({true, true, false, true}));

  std::cout << values.sort(true, false).asc();
  return 0;
}
