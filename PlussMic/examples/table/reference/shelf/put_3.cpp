#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "Bola", "Chen"}));
  auto mask = names.compare("Bola", ShelfBinaryCompareOp::Eq);

  auto out = names.put(mask, "REDACTED");
  std::cout << out; std::cout << "\n";
  return 0;
}
