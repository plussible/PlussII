#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.stack() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stack: " << e.message() << "\n";
  }
  return 0;
}
