#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.dropnull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropnull: " << e.message() << "\n";
  }
  return 0;
}
