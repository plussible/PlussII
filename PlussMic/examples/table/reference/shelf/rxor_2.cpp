#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series(std::vector<bool>{true, true, false, false}));
  auto b = Shelf(pluss::make_series(std::vector<bool>{true, false, true, false}));
  std::cout << a.rxor(b) << "\n";
  std::cout << b.rxor(a) << "\n";
  return 0;
}
