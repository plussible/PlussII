#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << std::boolalpha << data.contains("score") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "contains: " << e.message() << "\n";
  }
  return 0;
}
