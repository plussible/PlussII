#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto flags = Shelf(pluss::make_series(std::vector<bool>{true, false, true, true}));
  auto trues = flags.count(true);
  auto falses = flags.count(false);
  std::cout << "trues: " << trues.to_int() << ", falses: " << falses.to_int();
  return 0;
}
