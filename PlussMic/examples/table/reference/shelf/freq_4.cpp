#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto regions = Shelf(pluss::make_note({"east", "west", "east", "north"}));
  auto tied = regions.freq();
  std::cout << tied; std::cout << "\n";
  return 0;
}
