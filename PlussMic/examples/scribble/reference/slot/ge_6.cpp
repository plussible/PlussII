#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto numbers = Slot(pluss::make_series({1.0, 2.0}));
  const auto words = Slot(pluss::make_note({"a", "b"}));
  try {
    std::cout << numbers.ge(words).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ge: " << e.message() << "\n";
  }
  return 0;
}
