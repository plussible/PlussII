#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::load_json("missing.json") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_json: " << e.message() << "\n";
  }
  return 0;
}
