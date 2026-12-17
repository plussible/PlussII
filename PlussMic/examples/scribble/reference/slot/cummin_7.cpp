#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.cummin();
  } catch (const pluss::Error& e) {
    std::cout << "cummin: " << e.message() << "\n";
  }
  return 0;
}
