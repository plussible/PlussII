#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.derive("a", "b", "+") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "derive: " << e.message() << "\n";
  }
  return 0;
}
