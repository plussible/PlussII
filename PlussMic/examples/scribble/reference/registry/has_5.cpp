#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.has(3.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "has: " << e.message() << "\n";
  }
  return 0;
}
