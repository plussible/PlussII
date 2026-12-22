#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.isneginf().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isneginf: " << e.message() << "\n";
  }
  return 0;
}
