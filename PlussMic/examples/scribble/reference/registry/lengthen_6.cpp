#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.lengthen() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lengthen: " << e.message() << "\n";
  }
  return 0;
}
