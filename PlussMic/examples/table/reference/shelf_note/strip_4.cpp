#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto skus = Shelf(pluss::make_note({"  SKU-1001\n", "\tSKU-1002", "SKU-1003   "}));
  Shelf bad;
  try {
    auto out = bad.nt().strip();
  } catch (const pluss::Error& e) {
    std::cout << "strip: " << e.message() << "\n";
  }
  return 0;
}
