#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto mask = scores.compare(15.0, ShelfBinaryCompareOp::Gt);
  auto replacements = Shelf(pluss::make_series({-1.0, -2.0, -3.0}));

  auto out = scores.put(mask, replacements);
  std::cout << out; std::cout << "\n";
  return 0;
}
