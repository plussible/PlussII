#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = Shelf(pluss::make_note({"Ada", "BOLA", "cHeN"}));
  Shelf bad;
  try {
    auto out = bad.compare("BOLA", ShelfBinaryCompareOp::Eq);
  } catch (const pluss::Error& e) {
    std::cout << "compare: " << e.message() << "\n";
  }
  return 0;
}
