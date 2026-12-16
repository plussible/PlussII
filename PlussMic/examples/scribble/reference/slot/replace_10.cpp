#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"apple", "pear"}));
  try {
    std::cout << words.replace(1.0, 2.0).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "replace: " << e.message() << "\n";
  }
  return 0;
}
