#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", "Tema"}));
  auto out = cities.duplicated();
  std::cout << out; std::cout << "\n";
  return 0;
}
