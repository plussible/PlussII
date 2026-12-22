#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.pivot("a", "b", "c") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot: " << e.message() << "\n";
  }
  return 0;
}
