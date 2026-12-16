#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto shorter = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.compare(shorter, pluss::table::ShelfBinaryCompareOp::Lt).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "compare: " << e.message() << "\n";
  }
  return 0;
}
