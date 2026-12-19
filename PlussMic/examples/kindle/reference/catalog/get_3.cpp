#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << std::boolalpha << data.get("score").has_value() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "get: " << e.message() << "\n";
  }
  return 0;
}
