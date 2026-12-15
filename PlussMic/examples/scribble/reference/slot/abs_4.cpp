#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({-1.5, "text", 2.5});
  try {
    std::cout << mixed.abs().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "abs: " << e.message() << "\n";
  }
  return 0;
}
