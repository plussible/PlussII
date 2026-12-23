#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"SKU-1001", "sku-1002", "REF-2003"}));
  Shelf bad;
  try {
    auto out = bad.nt().starts("SKU-");
  } catch (const pluss::Error& e) {
    std::cout << "starts: " << e.message() << "\n";
  }
  return 0;
}
