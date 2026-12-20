#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::load_streams("missing_folder") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_streams: " << e.message() << "\n";
  }
  return 0;
}
