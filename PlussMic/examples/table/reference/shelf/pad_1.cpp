#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = Shelf(pluss::make_note({"A", "BB", "CCCC", ""}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  std::cout << codes; std::cout << "\n";

  auto left = codes.pad(6, TextAlign::Left, '.');
  auto right = codes.pad(6, TextAlign::Right, '.');
  auto center = codes.pad(6, TextAlign::Center, '.');
  std::cout << left; std::cout << "\n";
  std::cout << right; std::cout << "\n";
  std::cout << center; std::cout << "\n";
  return 0;
}
