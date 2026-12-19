#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  try {
    data.rename_("a", "b");
  } catch (const pluss::Error& e) {
    std::cout << "rename_: " << e.message() << "\n";
  }
  return 0;
}
