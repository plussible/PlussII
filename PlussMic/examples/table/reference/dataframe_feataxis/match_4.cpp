#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"sales_price", Shelf(pluss::make_series({1.5, 2.0, 1.8}))},
       {"city",        Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}});
  DataFrame bad;
  try {
    auto out = bad.feataxis().match("^sales_");
  } catch (const pluss::Error& e) {
    std::cout << "match: " << e.message() << "\n";
  }
  return 0;
}
