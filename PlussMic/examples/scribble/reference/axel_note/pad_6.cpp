#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.nt().pad(7).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pad: " << e.message() << "\n";
  }
  return 0;
}
