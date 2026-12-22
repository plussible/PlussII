#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.radd(10.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "radd: " << e.message() << "\n";
  }
  return 0;
}
