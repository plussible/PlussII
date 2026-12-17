#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << "prod: " << nothing.prod().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "prod: " << e.message() << "\n";
  }
  return 0;
}
