#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"city",   pluss::make_note({"Accra", "Tema", "Kumasi", "Tamale"})},
      {"region", pluss::make_note({"south", "south", "middle", "north"})},
      {"units",  pluss::make_series({10.0, 7.0, 12.0, 5.0})},
      {"price",  pluss::make_series({3.0, 4.0, 2.5, 5.0})},
  });

  auto labeled = sales.labels().set(
      pluss::make_note({"row-a", "row-b", "row-c", "row-d"}));
  std::cout << labeled; std::cout << "\n";
  return 0;
}
