#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}));
  auto groups = Shelf(pluss::make_note({"A", "A", "B", "B", "A", "B"}));

  auto out = values.ts().grouped(groups, 2);
  std::cout << out; std::cout << "\n";
  return 0;
}
