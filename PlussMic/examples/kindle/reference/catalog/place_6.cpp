#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.place("a", "b") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "place: " << e.message() << "\n";
  }
  return 0;
}
