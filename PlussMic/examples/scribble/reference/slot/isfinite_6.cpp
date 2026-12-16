#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0});
  try {
    std::cout << mixed.isfinite().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isfinite: " << e.message() << "\n";
  }
  return 0;
}
