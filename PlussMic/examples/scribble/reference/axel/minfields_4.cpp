#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.minfields() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "minfields: " << e.message() << "\n";
  }
  return 0;
}
