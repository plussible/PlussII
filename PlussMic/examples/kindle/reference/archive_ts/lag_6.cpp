#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ts().lag(1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lag: " << e.message() << "\n";
  }
  return 0;
}
