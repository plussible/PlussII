#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.bottom("score", 2) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bottom: " << e.message() << "\n";
  }
  return 0;
}
