#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  std::cout << "numbers: " << data.count().to_int() << "\n";
  std::cout << "with gaps: " << gaps.count().to_int() << "\n";
  std::cout << "text: " << words.count().to_int() << "\n";
  return 0;
}
