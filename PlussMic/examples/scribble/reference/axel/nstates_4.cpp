#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.nstates() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nstates: " << e.message() << "\n";
  }
  return 0;
}
