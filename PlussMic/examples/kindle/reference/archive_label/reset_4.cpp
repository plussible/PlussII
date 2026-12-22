#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.label().reset() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reset: " << e.message() << "\n";
  }
  return 0;
}
