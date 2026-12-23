#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"SKU-1001", "sku-1002", "REF-2003"}));
  auto out = codes.nt().starts("SKU-");
  std::cout << out; std::cout << "\n";
  return 0;
}
