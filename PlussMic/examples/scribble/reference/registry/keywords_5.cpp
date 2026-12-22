#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.keywords("text") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "keywords: " << e.message() << "\n";
  }
  return 0;
}
