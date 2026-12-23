#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note({"A", "BB", "CCCC", ""}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << codes; std::cout << "\n";

  auto left = codes.nt().pad(6, TextAlign::Left, '.');
  auto right = codes.nt().pad(6, TextAlign::Right, '.');
  auto center = codes.nt().pad(6, TextAlign::Center, '.');
  return 0;
}
