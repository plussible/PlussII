#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.tl().quarter() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "quarter: " << e.message() << "\n";
  }
  return 0;
}
