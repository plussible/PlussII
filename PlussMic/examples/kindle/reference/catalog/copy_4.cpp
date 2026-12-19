#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    const auto copy = data.copy();
  } catch (const pluss::Error& e) {
    std::cout << "copy: " << e.message() << "\n";
  }
  return 0;
}
