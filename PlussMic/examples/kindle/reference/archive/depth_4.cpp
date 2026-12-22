#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "depth: " << e.message() << "\n";
  }
  return 0;
}
