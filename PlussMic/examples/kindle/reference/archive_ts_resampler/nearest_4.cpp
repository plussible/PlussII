#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ts().resample("D").nearest() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nearest: " << e.message() << "\n";
  }
  return 0;
}
