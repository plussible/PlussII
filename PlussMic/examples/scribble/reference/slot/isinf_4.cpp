#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.isinf().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isinf: " << e.message() << "\n";
  }
  return 0;
}
