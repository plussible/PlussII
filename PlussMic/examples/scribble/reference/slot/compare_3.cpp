#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"apple", "pear", "fig", "pear"}));
  std::cout << data.compare("g", pluss::table::ShelfBinaryCompareOp::Lt).tabelize().to_string() << "\n";
  return 0;
}
