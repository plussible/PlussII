#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().second().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "second: " << e.message() << "\n";
  }
  return 0;
}
