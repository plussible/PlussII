#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}))},
      {"product", Shelf(pluss::make_note({"Laptop", "Laptop", "Phone", "Laptop", "Phone"}))},
      {"units",   Shelf(pluss::make_series({2.0, 4.0, 1.0, 3.0, 5.0}))},
  });

  auto out = sales.pivot_table("city", "product", "units", DataFrame::GroupOp::Sum);
  std::cout << out; std::cout << "\n";
  return 0;
}
