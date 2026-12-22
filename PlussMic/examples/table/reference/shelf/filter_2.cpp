#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 25.0, 30.0, 15.0}));
  auto mask = scores.gt(20.0).as_series();
  auto out2 = scores.filter(mask);
  std::cout << out2; std::cout << "\n";
  return 0;
}
