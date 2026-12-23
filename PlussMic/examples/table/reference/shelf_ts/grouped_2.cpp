#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values2 = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto groups2 = Shelf(
      pluss::make_note({"A", "x", "B", "y"}),
      pluss::make_series(std::vector<bool>{true, false, true, false})
  );

  auto out2 = values2.ts().grouped(groups2, 2);
  std::cout << out2; std::cout << "\n";
  return 0;
}
