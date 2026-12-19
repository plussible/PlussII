#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    data.show();
  } catch (const pluss::Error& e) {
    std::cout << "show: " << e.message() << "\n";
  }
  return 0;
}
