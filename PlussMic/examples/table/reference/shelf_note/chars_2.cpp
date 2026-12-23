#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"hello world", "Accra", "ab", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out2 = words.nt().chars(-1, std::nullopt, -1);
  std::cout << out2; std::cout << "\n";
  return 0;
}
