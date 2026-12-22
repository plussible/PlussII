#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 0.0, 3.0}), pluss::make_series(std::vector<bool>{true, false, true}));
  Shelf bad;
  try {
    std::cout << bad.notnull() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "notnull: " << e.message() << "\n";
  }
  return 0;
}
