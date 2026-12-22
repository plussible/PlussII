#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 25.0, 30.0, 15.0}));
  auto out = scores.filter(scores.gt(20.0));
  std::cout << out; std::cout << "\n";
  return 0;
}
