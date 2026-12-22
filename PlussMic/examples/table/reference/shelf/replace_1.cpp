#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"cat and cat", "Cat there", "no match", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  std::cout << cities; std::cout << "\n";

  auto out1 = cities.replace("cat", "dog");
  std::cout << out1; std::cout << "\n";
  return 0;
}
