#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0}));
  auto out = scores.rank();
  std::cout << out; std::cout << "\n";
  return 0;
}
