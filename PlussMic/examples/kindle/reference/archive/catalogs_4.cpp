#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.catalogs().size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "catalogs: " << e.message() << "\n";
  }
  return 0;
}
