#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}),
      pluss::make_series(std::vector<bool>{true, false, true}));
  auto out2 = cities.fillnull("Unknown");
  std::cout << out2; std::cout << "\n";
  return 0;
}
