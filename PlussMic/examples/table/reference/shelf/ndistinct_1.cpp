#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi"}));
  auto out = cities.ndistinct();
  std::cout << out.to_int();
  return 0;
}
