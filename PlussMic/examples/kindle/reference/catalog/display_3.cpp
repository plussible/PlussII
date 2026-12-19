#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    data.display();
  } catch (const pluss::Error& e) {
    std::cout << "display: " << e.message() << "\n";
  }
  return 0;
}
