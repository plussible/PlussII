#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ts().resample("D").last() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "last: " << e.message() << "\n";
  }
  return 0;
}
