#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.head(1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "head: " << e.message() << "\n";
  }
  return 0;
}
