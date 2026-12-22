#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.label().values() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "values: " << e.message() << "\n";
  }
  return 0;
}
