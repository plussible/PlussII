#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({1.0, 2.0}));
  auto c1 = values.compare(1.0, ShelfBinaryCompareOp::Eq);
  auto c2 = values.compare(2.0, ShelfBinaryCompareOp::Eq);
  auto choice_one = Shelf(pluss::make_series({100.0}));

  try {
    auto out = Shelf::select({c1, c2}, {choice_one}, -1.0);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
