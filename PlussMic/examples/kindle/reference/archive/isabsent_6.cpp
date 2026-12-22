#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.isabsent() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isabsent: " << e.message() << "\n";
  }
  return 0;
}
