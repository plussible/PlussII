#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.isinf().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isinf: " << e.message() << "\n";
  }
  return 0;
}
