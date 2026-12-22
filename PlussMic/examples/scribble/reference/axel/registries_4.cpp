#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.registries().size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "registries: " << e.message() << "\n";
  }
  return 0;
}
