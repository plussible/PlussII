#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::cout << cities; std::cout << "\n";

  auto out = cities.nt().length();
  std::cout << out; std::cout << "\n";
  return 0;
}
