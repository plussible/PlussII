#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.sort_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sort_depth: " << e.message() << "\n";
  }
  return 0;
}
