#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = pluss::table::DataFrame({
      {"sales_units", pluss::table::Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"sales_price", pluss::table::Shelf(pluss::make_series({1.5, 2.0, 1.8}))},
      {"city", pluss::table::Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto feataxis = df.feataxis();

  auto out = feataxis.duration();
  std::cout << out; std::cout << "\n";
  return 0;
}
