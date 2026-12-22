#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "TEMA", "Kumasi"}));

  auto lowered = cities.nt().lower();
  std::cout << lowered; std::cout << "\n";
  auto starts_a = cities.nt().starts("A");
  std::cout << starts_a; std::cout << "\n";
  return 0;
}
