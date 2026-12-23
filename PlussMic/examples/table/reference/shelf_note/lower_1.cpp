#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "TEMA", "Kumasi"}));
  auto out = cities.nt().lower();
  std::cout << out; std::cout << "\n";
  return 0;
}
