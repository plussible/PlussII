#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto mask = Shelf(pluss::make_series({true, false, true}));
  auto replacements = Shelf(pluss::make_series({500.0, 999.0, 700.0}));
  auto both = orders.features({"id", "sales"}).put(mask, replacements);
  std::cout << both; std::cout << "\n";
  return 0;
}
