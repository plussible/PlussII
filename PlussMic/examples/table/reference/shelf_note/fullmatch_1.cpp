#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"SKU-1001", "SKU-42", "SKU-4"}));
  auto out = codes.nt().fullmatch("SKU-[0-9]{2}");
  std::cout << out; std::cout << "\n";
  return 0;
}
