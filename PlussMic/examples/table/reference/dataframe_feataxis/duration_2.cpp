#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = pluss::table::DataFrame({
      {"sales_units", pluss::table::Shelf(pluss::make_series({90.0, 120.0, 100.0}))},
      {"sales_price", pluss::table::Shelf(pluss::make_series({1.8, 2.0, 1.5}))},
      {"city", pluss::table::Shelf(pluss::make_note({"Kumasi", "Tema", "Accra"}))},
  });
  auto feataxis = df.feataxis();

  auto out = feataxis.duration();
  std::cout << out; std::cout << "\n";
  return 0;
}
