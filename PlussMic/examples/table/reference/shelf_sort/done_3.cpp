#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({30.0, 10.0, 20.0}));

  Shelf sorted = values.sort();
  std::cout << sorted; std::cout << "\n";
  return 0;
}
