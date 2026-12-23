#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"SKU-1001", "SKU-42", "SKU-4"}));
  Shelf bad;
  try {
    auto out = bad.nt().fullmatch("SKU-[0-9]{2}");
  } catch (const pluss::Error& e) {
    std::cout << "fullmatch: " << e.message() << "\n";
  }
  return 0;
}
