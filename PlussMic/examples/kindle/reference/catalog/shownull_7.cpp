#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.shownull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shownull: " << e.message() << "\n";
  }
  return 0;
}
