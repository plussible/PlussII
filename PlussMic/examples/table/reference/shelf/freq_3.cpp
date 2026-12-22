#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_note({"Accra", "x", "Tema"}),
      pluss::make_series(std::vector<bool>{true, false, true}));

  auto out = with_gap.freq({.dropnull = false, .sort = false});
  std::cout << out; std::cout << "\n";
  return 0;
}
