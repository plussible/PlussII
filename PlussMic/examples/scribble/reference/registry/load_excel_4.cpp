#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::load_excel("missing.xlsx") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_excel: " << e.message() << "\n";
  }
  return 0;
}
