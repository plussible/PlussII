#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note({"A", "BB", "CCCC", ""}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto unchanged = codes.nt().pad(3, TextAlign::Left, '.');
  std::cout << unchanged; std::cout << "\n";
  return 0;
}
