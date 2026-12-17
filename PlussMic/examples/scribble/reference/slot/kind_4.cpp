#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a"}), pluss::make_series({false}));
  std::cout << std::boolalpha << (data.kind() == pluss::scribble::SlotKind::Note) << "\n";
  return 0;
}
