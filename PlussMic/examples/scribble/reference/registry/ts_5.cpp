#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.ts().diff() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ts: " << e.message() << "\n";
  }
  return 0;
}
