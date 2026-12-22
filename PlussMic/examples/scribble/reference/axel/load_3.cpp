#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  try {
    std::cout << Axel::load("missing.snapshot") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load: " << e.message() << "\n";
  }
  return 0;
}
