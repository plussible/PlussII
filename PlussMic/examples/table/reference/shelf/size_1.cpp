#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto numbers = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto words = Shelf(pluss::make_note({"a", "b"}));
  std::cout << numbers.size() << "\n";
  std::cout << words.size();
  return 0;
}
