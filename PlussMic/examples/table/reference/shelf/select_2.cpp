#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto is_one = values.compare(1.0, ShelfBinaryCompareOp::Eq);
  auto is_two = values.compare(2.0, ShelfBinaryCompareOp::Eq);

  auto choice_one = Shelf(pluss::make_series({100.0}));
  auto choice_two = Shelf(pluss::make_series({200.0}));

  auto out = Shelf::select({is_one, is_two}, {choice_one, choice_two}, -1.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
