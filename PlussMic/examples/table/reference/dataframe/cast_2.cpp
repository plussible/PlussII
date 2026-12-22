#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  ShelfCastOptions numeric;
  numeric.series_dtype = pluss::codem::ScalarType::Float64;

  auto amounts = DataFrame({
      {"amount_text", Shelf(pluss::make_note({"10.5", "oops"}))},
      {"city",        Shelf(pluss::make_note({"Accra", "Tema"}))},
  });

  auto parsed = amounts.features({"amount_text"}).cast(numeric).series();
  std::cout << parsed; std::cout << "\n";
  return 0;
}
