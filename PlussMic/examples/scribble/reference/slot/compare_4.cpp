#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const bool want_strict = true;
  const auto op = want_strict ? pluss::table::ShelfBinaryCompareOp::Gt : pluss::table::ShelfBinaryCompareOp::Ge;
  std::cout << data.compare(5.0, op).tabelize().to_string() << "\n";
  return 0;
}
