#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto city_valid = pluss::make_series({true, false, false, true, false, true}, pluss::ScalarType::Bool);
  auto orders = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "", "", "Tema", "", "Kumasi"}), city_valid)},
  });

  std::cout << orders; std::cout << "\n";
  auto filled = orders.bfill();
  std::cout << filled; std::cout << "\n";
  return 0;
}
