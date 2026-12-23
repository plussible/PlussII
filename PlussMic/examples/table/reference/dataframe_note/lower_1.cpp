#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city", Shelf(
          pluss::make_note({"Accra", "TEMA", "Kumasi"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
      {"code", Shelf(pluss::make_note({"GH-001", "Gh-002", "gh-003"}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3"})));
  std::cout << orders; std::cout << "\n";

  auto out = orders.nt().lower();
  std::cout << out; std::cout << "\n";
  return 0;
}
