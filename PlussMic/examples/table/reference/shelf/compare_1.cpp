#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));

  auto out = scores.compare(20.0, ShelfBinaryCompareOp::Ge);
  std::cout << out; std::cout << "\n";
  return 0;
}
