#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"apple", "pear", "fig", "pear"}));
  try {
    std::cout << data.between("b", "g").tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "between: " << e.message() << "\n";
  }
  return 0;
}
