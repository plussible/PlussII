#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  try {
    data.title_("x");
  } catch (const pluss::Error& e) {
    std::cout << "title_: " << e.message() << "\n";
  }
  return 0;
}
