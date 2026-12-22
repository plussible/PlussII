#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"status", pluss::make_note({"shipped", "pending", "cancelled", "shipped", "returned"})},
  }, pluss::make_note({"o1", "o2", "o3", "o4", "o5"}));

  auto closed_states = Shelf(pluss::make_note({"shipped", "cancelled"}));
  auto out = orders.has(closed_states);
  std::cout << out; std::cout << "\n";
  return 0;
}
