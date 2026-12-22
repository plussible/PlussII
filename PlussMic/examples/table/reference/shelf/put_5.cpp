#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola", "Chen"}));
  auto mask = names.compare("Bola", ShelfBinaryCompareOp::Eq);
  Shelf bad;
  try {
    auto out = bad.put(mask, "REDACTED");
  } catch (const pluss::Error& e) {
    std::cout << "put: " << e.message() << "\n";
  }
  return 0;
}
