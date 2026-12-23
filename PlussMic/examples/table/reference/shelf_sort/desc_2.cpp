#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto words = Shelf(pluss::make_note({"pear", "apple", "fig"}));

  std::cout << words.sort().desc();
  return 0;
}
