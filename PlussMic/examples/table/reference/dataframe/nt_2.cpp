#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",   Shelf(pluss::make_series({1, 2, 3}))},
      {"city", Shelf(pluss::make_note({"Accra", "TEMA", "Kumasi"}))},
  });
  auto lengths = orders.features({"city"}).nt().length();
  std::cout << lengths; std::cout << "\n";
  return 0;
}
