#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "size: " << e.message() << "\n";
  }
  return 0;
}
