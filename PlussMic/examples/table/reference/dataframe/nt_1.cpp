#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",   Shelf(pluss::make_series({1, 2, 3}))},
      {"city", Shelf(pluss::make_note({"Accra", "TEMA", "Kumasi"}))},
  });
  std::cout << orders; std::cout << "\n";
  auto lowered = orders.features({"city"}).nt().lower();
  std::cout << lowered; std::cout << "\n";
  return 0;
}
