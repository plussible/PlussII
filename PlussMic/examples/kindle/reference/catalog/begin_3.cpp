#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    for (const auto& name : data) std::cout << name << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "begin: " << e.message() << "\n";
  }
  return 0;
}
