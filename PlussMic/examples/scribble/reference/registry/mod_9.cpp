#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.mod(2.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mod: " << e.message() << "\n";
  }
  return 0;
}
