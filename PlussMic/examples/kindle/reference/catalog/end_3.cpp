#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << (data.begin() == data.end()) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "end: " << e.message() << "\n";
  }
  return 0;
}
