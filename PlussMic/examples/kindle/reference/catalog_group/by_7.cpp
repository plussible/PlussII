#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.group().by("a").count() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "by: " << e.message() << "\n";
  }
  return 0;
}
