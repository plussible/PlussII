#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({72.0, 85.0, 91.0}));
  auto targets = Shelf(pluss::make_series({72.0, 80.0, 95.0}));
  auto out_pair = scores.le(targets);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
