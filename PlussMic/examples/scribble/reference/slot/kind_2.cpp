#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << std::boolalpha << (data.kind() == pluss::scribble::SlotKind::Timeline) << "\n";
  const auto spans = Slot(pluss::duration::nanos({5}, {1}));
  std::cout << std::boolalpha << (spans.kind() == pluss::scribble::SlotKind::Duration) << "\n";
  return 0;
}
