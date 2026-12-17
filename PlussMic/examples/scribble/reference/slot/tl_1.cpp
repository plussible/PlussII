#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << data.tl().year() << "\n";
  std::cout << data.tl().month() << "\n";
  return 0;
}
