#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ts().resample("D").mean() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "resample: " << e.message() << "\n";
  }
  return 0;
}
