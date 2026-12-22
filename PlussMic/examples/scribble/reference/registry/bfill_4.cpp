#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.bfill() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bfill: " << e.message() << "\n";
  }
  return 0;
}
