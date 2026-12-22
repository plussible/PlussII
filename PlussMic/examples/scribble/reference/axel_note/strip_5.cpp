#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.nt().strip().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "strip: " << e.message() << "\n";
  }
  return 0;
}
