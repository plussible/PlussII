#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Accra"}));
  auto prop = cities.freq({.kind = ShelfFreqKind::Prop});
  std::cout << prop; std::cout << "\n";
  return 0;
}
