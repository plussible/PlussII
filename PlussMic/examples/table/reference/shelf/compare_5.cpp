#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series({1.0, 2.0}));
  auto b = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto out = a.compare(b, ShelfBinaryCompareOp::Eq);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
