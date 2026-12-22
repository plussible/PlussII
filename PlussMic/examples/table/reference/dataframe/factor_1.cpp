#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",   Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"city", Shelf(pluss::make_note({"Tema", "Accra", "Tema", "Kumasi", ""}),
                      pluss::make_series({true, true, true, true, false}, pluss::ScalarType::Bool))},
  });
  std::cout << orders; std::cout << "\n";
  auto factored = orders.factor("city");
  std::cout << factored.codes;
  std::cout << factored.levels;
  return 0;
}
