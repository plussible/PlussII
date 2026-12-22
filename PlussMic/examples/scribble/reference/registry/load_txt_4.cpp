#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::load_txt("missing.txt") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_txt: " << e.message() << "\n";
  }
  return 0;
}
