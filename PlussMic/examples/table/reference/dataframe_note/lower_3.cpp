#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city", Shelf(
          pluss::make_note({"Kumasi", "TEMA", "Accra"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
      {"code", Shelf(pluss::make_note({"gh-003", "Gh-002", "GH-001"}))},
  }, Shelf(pluss::make_note({"p3", "p2", "p1"})));
  std::cout << orders; std::cout << "\n";

  auto out = orders.nt().lower();
  std::cout << out; std::cout << "\n";
  return 0;
}
