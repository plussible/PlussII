#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.slice(0, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "slice: " << e.message() << "\n";
  }
  return 0;
}
