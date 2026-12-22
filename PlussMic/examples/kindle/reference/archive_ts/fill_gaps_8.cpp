#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ts().fill_gaps() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fill_gaps: " << e.message() << "\n";
  }
  return 0;
}
