#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out3 = scores.slice(4, 1);
  std::cout << out3; std::cout << "\n";
  return 0;
}
