#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Accra"}));
  auto counts = cities.freq();
  std::cout << counts; std::cout << "\n";
  return 0;
}
