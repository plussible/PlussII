#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out4 = scores.sample(0.4, 11, false);
  std::cout << out4.size();
  return 0;
}
