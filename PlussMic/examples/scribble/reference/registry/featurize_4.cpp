#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.featurize("text") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "featurize: " << e.message() << "\n";
  }
  return 0;
}
