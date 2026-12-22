#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.contingency("a", "b") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "contingency: " << e.message() << "\n";
  }
  return 0;
}
