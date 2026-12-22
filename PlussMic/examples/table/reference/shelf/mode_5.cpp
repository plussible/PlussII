#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"apple", "banana", "apple", "cherry"}));
  auto out5 = words.mode();
  std::cout << out5; std::cout << "\n";
  return 0;
}
