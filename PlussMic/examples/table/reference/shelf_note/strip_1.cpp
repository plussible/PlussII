#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto skus = Shelf(pluss::make_note({"  SKU-1001\n", "\tSKU-1002", "SKU-1003   "}));
  auto out = skus.nt().strip();
  std::cout << out; std::cout << "\n";
  return 0;
}
