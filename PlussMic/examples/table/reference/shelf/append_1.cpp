#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto first = Shelf(pluss::make_series({10.0, 20.0}));
  auto second = Shelf(pluss::make_series({30.0, 40.0}));
  auto out = first.append(second);
  std::cout << out; std::cout << "\n";
  return 0;
}
