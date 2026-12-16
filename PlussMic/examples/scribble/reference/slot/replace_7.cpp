#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto times = Slot(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}));
  std::cout << times.replace(pluss::make_timeline({"2025-02-01"}), pluss::make_timeline({"1999-01-01"})).tabelize().to_string() << "\n";
  std::cout << times.replace(pluss::make_timeline({"2025-02-01"}), pluss::series::null).tabelize().to_string() << "\n";
  return 0;
}
