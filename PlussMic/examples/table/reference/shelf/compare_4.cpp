#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto stamps = Shelf(pluss::make_timeline({
      "2024-01-01T00:00:00Z",
      "2024-02-01T00:00:00Z",
  }));

  auto out = stamps.compare("2024-01-15T00:00:00Z", ShelfBinaryCompareOp::Lt);
  std::cout << out; std::cout << "\n";
  return 0;
}
