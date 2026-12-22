#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 25.0, 30.0, 15.0}));
  auto mask3 = pluss::make_series(std::vector<bool>{true, false, true, false});
  auto out3 = scores.filter(mask3);
  std::cout << out3; std::cout << "\n";
  return 0;
}
