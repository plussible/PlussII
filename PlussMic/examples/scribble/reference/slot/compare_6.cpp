#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0, "fig"});
  std::cout << mixed.compare(5.0, pluss::table::ShelfBinaryCompareOp::Lt, pluss::scribble::Policy::series_only).tabelize().to_string() << "\n";
  return 0;
}
