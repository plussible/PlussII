#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.minrecords() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "minrecords: " << e.message() << "\n";
  }
  return 0;
}
