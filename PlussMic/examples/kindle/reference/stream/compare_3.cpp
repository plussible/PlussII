#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"apple", "pear", "fig", "pear"}));
  std::cout << data.compare("g", pluss::table::ShelfBinaryCompareOp::Lt).to_string() << "\n";
  return 0;
}
