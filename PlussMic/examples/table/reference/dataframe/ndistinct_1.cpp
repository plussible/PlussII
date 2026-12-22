#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",   Shelf(pluss::make_series({1, 2, 3, 4}))},
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi"}))},
  });
  std::cout << orders; std::cout << "\n";
  auto counts = orders.ndistinct();
  std::cout << counts; std::cout << "\n";
  return 0;
}
