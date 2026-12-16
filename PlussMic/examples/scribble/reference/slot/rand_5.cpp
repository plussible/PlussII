#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto flags = Slot(pluss::make_series({true, false, true, false}));
  const auto numbers = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}));
  try {
    std::cout << flags.rand(numbers).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rand: " << e.message() << "\n";
  }
  return 0;
}
