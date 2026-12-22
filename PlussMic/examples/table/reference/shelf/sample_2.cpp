#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out2 = scores.sample(100, 7, false);
  std::cout << out2.size();
  return 0;
}
