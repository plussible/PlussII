#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",   Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"city", Shelf(pluss::make_note({"Tema", "Accra", "Tema", "Kumasi", ""}),
                      pluss::make_series({true, true, true, true, false}, pluss::ScalarType::Bool))},
  });
  auto sorted_factor = orders.factor("city", false, /*sort_levels=*/true);
  std::cout << sorted_factor.codes;
  std::cout << sorted_factor.levels;
  return 0;
}
