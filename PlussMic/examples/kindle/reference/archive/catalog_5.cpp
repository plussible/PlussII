#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.catalog(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "catalog: " << e.message() << "\n";
  }
  return 0;
}
