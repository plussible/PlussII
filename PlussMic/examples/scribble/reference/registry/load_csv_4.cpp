#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::load_csv("missing.csv") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_csv: " << e.message() << "\n";
  }
  return 0;
}
