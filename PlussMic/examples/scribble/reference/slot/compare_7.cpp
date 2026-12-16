#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0, "fig"});
  std::cout << mixed.compare("fig", pluss::table::ShelfBinaryCompareOp::Ge, pluss::scribble::Policy::note_only).tabelize().to_string() << "\n";
  return 0;
}
