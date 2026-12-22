#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"banana", "apple", "cherry"}));
  auto out5 = words.arrange();
  std::cout << out5; std::cout << "\n";
  return 0;
}
