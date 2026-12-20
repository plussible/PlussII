#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::from_json("not json") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "from_json: " << e.message() << "\n";
  }
  return 0;
}
