#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.nt().matches("a").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "matches: " << e.message() << "\n";
  }
  return 0;
}
