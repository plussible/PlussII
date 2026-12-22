#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.floordiv(2.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "floordiv: " << e.message() << "\n";
  }
  return 0;
}
