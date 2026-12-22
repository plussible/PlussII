#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().leap().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "leap: " << e.message() << "\n";
  }
  return 0;
}
