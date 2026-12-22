#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.se() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "se: " << e.message() << "\n";
  }
  return 0;
}
