#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.maxfields() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "maxfields: " << e.message() << "\n";
  }
  return 0;
}
