#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"city", Shelf(
          pluss::make_note({"Kumasi", "tema", "Accra"}),
          pluss::make_series(std::vector<bool>{true, true, false}))},
      {"code", Shelf(pluss::make_note({"GH-003", "Gh-002", "gh-001"}))},
  }, Shelf(pluss::make_note({"p3", "p2", "p1"})));

  auto out = orders.nt().upper();
  std::cout << out; std::cout << "\n";
  return 0;
}
