#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Accra"}))},
      {"product", Shelf(pluss::make_note({"A", "B", "A", "B", "A"}))},
      {"sales",   Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 95.0}))},
  });
  auto by_row = orders.tally();
  std::cout << by_row; std::cout << "\n";
  std::cout << by_row.dtypes();
  return 0;
}
