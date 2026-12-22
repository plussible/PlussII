#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.factor("q") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "factor: " << e.message() << "\n";
  }
  return 0;
}
