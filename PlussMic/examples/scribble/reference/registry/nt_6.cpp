#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.nt().upper() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nt: " << e.message() << "\n";
  }
  return 0;
}
