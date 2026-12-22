#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"hello world", "Accra", "ab", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out3 = words.chars(-1, std::nullopt, -1);
  std::cout << out3; std::cout << "\n";
  return 0;
}
