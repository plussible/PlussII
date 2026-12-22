#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.tl().day() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "day: " << e.message() << "\n";
  }
  return 0;
}
