#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"cat and cat", "Cat there", "no match"}));
  auto out = cities.nt().replace("cat", "dog");
  std::cout << out; std::cout << "\n";
  return 0;
}
