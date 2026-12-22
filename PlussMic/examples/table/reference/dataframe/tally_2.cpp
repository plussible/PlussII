#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Accra"}))},
      {"product", Shelf(pluss::make_note({"A", "B", "A", "B", "A"}))},
      {"sales",   Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0, 95.0}))},
  });
  auto by_city = orders.tally("city");
  std::cout << by_city; std::cout << "\n";
  return 0;
}
