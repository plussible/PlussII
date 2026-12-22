#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto original = Shelf(pluss::make_series({1.0, 2.0}),
      pluss::make_series(std::vector<bool>{true, false}));
  auto copy = original;

  copy.fillnull_(99.0);
  std::cout << original << "\n";
  std::cout << copy; std::cout << "\n";
  return 0;
}
