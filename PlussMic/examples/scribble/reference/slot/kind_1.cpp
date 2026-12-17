#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << (data.kind() == pluss::scribble::SlotKind::Series) << "\n";
  const auto words = Slot(pluss::make_note({"a"}));
  std::cout << std::boolalpha << (words.kind() == pluss::scribble::SlotKind::Note) << "\n";
  return 0;
}
