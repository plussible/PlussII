#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_timeline({"2025-01-01", "2025-06-15", "2026-03-01"}));
  std::cout << data.between("2025-01-01", "2025-12-31").to_string() << "\n";
  std::cout << data.between("2025-01-01", "2025-12-31", false, true).to_string() << "\n";
  return 0;
}
