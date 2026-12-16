#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto other = Slot(pluss::make_series({2.0, 5.0, 3.0, 5.0}));
  std::cout << data.compare(other, pluss::table::ShelfBinaryCompareOp::Ge).tabelize().to_string() << "\n";
  return 0;
}
