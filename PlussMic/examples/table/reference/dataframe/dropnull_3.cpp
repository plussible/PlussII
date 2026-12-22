#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto missing2 = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen", "Dede"})},
      {"quiz",    Shelf(pluss::make_series({10.0, 0.0, 0.0, 5.0}), pluss::make_series(std::vector<bool>{true, false, false, true}))},
      {"final",   Shelf(pluss::make_series({80.0, 75.0, 0.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, false, false}))},
  });

  auto kept_any = missing2.dropnull({"quiz", "final"}, false);
  std::cout << kept_any; std::cout << "\n";

  auto kept_all = missing2.dropnull({"quiz", "final"}, true);
  std::cout << kept_all; std::cout << "\n";
  return 0;
}
