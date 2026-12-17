#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  const auto times = Slot(pluss::make_timeline({"2025-03-01", "2025-01-01", "2025-02-01"}));
  std::cout << "text: " << words.csmin().to_int() << "\n";
  std::cout << "time: " << times.csmin().to_int() << "\n";
  return 0;
}
