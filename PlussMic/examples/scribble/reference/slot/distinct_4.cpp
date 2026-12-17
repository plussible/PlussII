#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.0, "fig", 1.0, "fig", 2.0});
  try {
    std::cout << mixed.distinct() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "distinct: " << e.message() << "\n";
  }
  const auto numbers = mixed.filter([](const pluss::scribble::SlotValue& value) { return value.kind() == pluss::scribble::SlotKind::Series; });
  std::cout << numbers.distinct() << "\n";
  return 0;
}
