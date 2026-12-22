#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.grep("text", "a") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "grep: " << e.message() << "\n";
  }
  return 0;
}
