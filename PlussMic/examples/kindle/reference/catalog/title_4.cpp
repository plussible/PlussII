#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.title("Sales") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "title: " << e.message() << "\n";
  }
  return 0;
}
