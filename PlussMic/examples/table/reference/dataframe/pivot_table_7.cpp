#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto null_keys = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}), pluss::make_series(std::vector<bool>{true, false, true, true}))},
      {"product", Shelf(pluss::make_note({"Laptop", "Laptop", "Phone", "Phone"}))},
      {"units",   Shelf(pluss::make_series({2.0, 4.0, 5.0, 1.0}))},
  });

  auto keep_null = null_keys.pivot_table("city",
                                         "product",
                                         "units",
                                         DataFrame::GroupOp::Sum,
                                         false);
  std::cout << keep_null; std::cout << "\n";
  return 0;
}
