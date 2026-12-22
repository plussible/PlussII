#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.similarity("text", "other") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "similarity: " << e.message() << "\n";
  }
  return 0;
}
