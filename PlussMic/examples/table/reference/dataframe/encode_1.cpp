#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  // The last row's city is missing; construct that NULL cell directly via an
  // explicit companion Bool validity Series (see count.md).
  auto city_valid = pluss::make_series({true, true, true, true, false}, pluss::ScalarType::Bool);

  auto customers = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", ""}), city_valid)},
      {"score", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << customers; std::cout << "\n";
  auto one_hot = customers.encode("city");
  std::cout << one_hot; std::cout << "\n";
  return 0;
}
