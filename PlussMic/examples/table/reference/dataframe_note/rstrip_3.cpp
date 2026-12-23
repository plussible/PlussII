#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto catalog = DataFrame({
      {"sku", Shelf(
          pluss::make_note({"  SKU-1001", "SKU-1002   ", "  SKU-1003", "SKU-1004"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3", "p4"})));
  DataFrame bad;
  try {
    auto out = bad.nt().rstrip();
  } catch (const pluss::Error& e) {
    std::cout << "rstrip: " << e.message() << "\n";
  }
  return 0;
}
