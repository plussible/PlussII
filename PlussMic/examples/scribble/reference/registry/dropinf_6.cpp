#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.dropinf() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropinf: " << e.message() << "\n";
  }
  return 0;
}
