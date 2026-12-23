#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note({"[[[SKU-1001]]]", "((SKU-1002))", "SKU-1003"}))},
  });
  std::cout << codes; std::cout << "\n";

  auto stripped = codes.nt().strip("[]()");
  std::cout << stripped; std::cout << "\n";
  return 0;
}
