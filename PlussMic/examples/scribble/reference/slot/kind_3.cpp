#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig"});
  std::cout << std::boolalpha << (data.kind() == pluss::scribble::SlotKind::Mixed) << "\n";
  return 0;
}
