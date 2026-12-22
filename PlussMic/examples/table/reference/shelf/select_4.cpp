#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto c1 = Shelf(pluss::make_series(std::vector<bool>{true, false}));
  auto c2 = Shelf(pluss::make_series(std::vector<bool>{false, true}));
  auto v1 = Shelf(pluss::make_series({1.0, 2.0}));
  try {
    auto out = Shelf::select({c1, c2}, {v1}, Shelf(pluss::make_series({0.0, 0.0})));
    std::cout << out << "\n";
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
