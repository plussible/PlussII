#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.ragged().has_value() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ragged: " << e.message() << "\n";
  }
  return 0;
}
