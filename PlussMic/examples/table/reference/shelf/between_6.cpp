#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto lower = Shelf(pluss::make_series({10.0, 20.0, 35.0, 35.0, 45.0}));
  auto upper = Shelf(pluss::make_series({15.0, 25.0, 35.0, 45.0, 50.0}));

  auto out = scores.between(lower, upper, true);
  std::cout << out; std::cout << "\n";
  return 0;
}
