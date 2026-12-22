#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.nrecords() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nrecords: " << e.message() << "\n";
  }
  return 0;
}
