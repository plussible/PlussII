#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto catalog = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"SKU-1001", "sku-1002", "REF-2003", "SKU-1004"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto skus_only = catalog.filter(catalog.nt().starts("SKU-").features("code"));
  std::cout << skus_only; std::cout << "\n";
  return 0;
}
