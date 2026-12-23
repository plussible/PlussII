#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto catalog = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"SKU-1001", "sku-1002", "REF-2003", "SKU-1004"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << catalog; std::cout << "\n";

  auto out = catalog.nt().starts("SKU-");
  std::cout << out; std::cout << "\n";
  return 0;
}
