#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto city_valid = pluss::make_series({true, false, false, true, false, true}, pluss::ScalarType::Bool);
  auto orders = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "", "", "Tema", "", "Kumasi"}), city_valid)},
  });
  auto partially_filled = orders.bfill(1);
  std::cout << partially_filled; std::cout << "\n";
  return 0;
}
