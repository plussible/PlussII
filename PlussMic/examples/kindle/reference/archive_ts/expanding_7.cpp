#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ts().expanding() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "expanding: " << e.message() << "\n";
  }
  return 0;
}
