#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.notinf().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "notinf: " << e.message() << "\n";
  }
  return 0;
}
