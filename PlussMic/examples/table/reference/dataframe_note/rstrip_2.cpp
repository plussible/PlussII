#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note({"[[[SKU-1001", "((SKU-1002", "SKU-1003"}))},
  });

  auto out2 = codes.nt().rstrip("])");
  std::cout << out2; std::cout << "\n";
  return 0;
}
