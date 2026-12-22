#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.clean("text") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clean: " << e.message() << "\n";
  }
  return 0;
}
