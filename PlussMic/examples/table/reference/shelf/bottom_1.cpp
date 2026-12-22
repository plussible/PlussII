#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0, 40.0}));
  auto out = scores.bottom(3);
  std::cout << out; std::cout << "\n";
  return 0;
}
