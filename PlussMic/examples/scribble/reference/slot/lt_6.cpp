#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto numbers = Slot(pluss::make_series({1.0, 2.0}));
  const auto words = Slot(pluss::make_note({"a", "b"}));
  try {
    std::cout << numbers.lt(words).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lt: " << e.message() << "\n";
  }
  return 0;
}
