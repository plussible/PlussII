#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.unstack("city") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unstack: " << e.message() << "\n";
  }
  return 0;
}
