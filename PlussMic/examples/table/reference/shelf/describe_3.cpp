#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", "Tema"}));
  auto out3 = cities.describe(false);
  std::cout << out3; std::cout << "\n";
  return 0;
}
