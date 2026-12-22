#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({72.0, 85.0, 91.0}));
  auto out = scores.lt(85.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
