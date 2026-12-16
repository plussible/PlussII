#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_timeline({"2025-01-01", "2025-06-15", "2026-03-01"}));
  std::cout << data.between("2025-01-01", "2025-12-31").tabelize().to_string() << "\n";
  std::cout << data.between("2025-01-01", "2025-12-31", false, true).tabelize().to_string() << "\n";
  return 0;
}
