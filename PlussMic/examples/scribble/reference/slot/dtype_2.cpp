#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.dtype() << "\n";
  const auto days = Slot(pluss::make_timeline({"2025-01-01"}));
  std::cout << days.dtype() << "\n";
  return 0;
}
