#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.keyaxis().suffix("a") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "suffix: " << e.message() << "\n";
  }
  return 0;
}
