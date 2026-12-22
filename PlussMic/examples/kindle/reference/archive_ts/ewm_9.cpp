#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ts().ewm(0.5) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ewm: " << e.message() << "\n";
  }
  return 0;
}
