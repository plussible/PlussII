#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out2 = scores.percentiles({0.0, 1.0});
  std::cout << out2; std::cout << "\n";
  return 0;
}
