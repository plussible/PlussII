#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.nfields() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nfields: " << e.message() << "\n";
  }
  return 0;
}
