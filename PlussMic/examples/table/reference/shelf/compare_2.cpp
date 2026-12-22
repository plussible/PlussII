#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "BOLA", "cHeN"}));

  auto out = names.compare("BOLA", ShelfBinaryCompareOp::Eq);
  std::cout << out; std::cout << "\n";
  return 0;
}
