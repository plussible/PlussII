#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.std_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "std_depth: " << e.message() << "\n";
  }
  return 0;
}
