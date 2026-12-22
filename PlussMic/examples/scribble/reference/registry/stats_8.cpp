#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.stats("text", "mean") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stats: " << e.message() << "\n";
  }
  return 0;
}
