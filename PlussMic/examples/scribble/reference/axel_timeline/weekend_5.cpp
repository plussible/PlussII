#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tl().weekend().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "weekend: " << e.message() << "\n";
  }
  return 0;
}
