#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ids = Shelf(pluss::make_note({"7", "42", "103"}));
  auto zero_padded = ids.pad(4, TextAlign::Right, '0');
  std::cout << zero_padded; std::cout << "\n";
  return 0;
}
