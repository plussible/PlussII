#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series(std::vector<bool>{true, true, false, false}));
  auto b = Shelf(pluss::make_series(std::vector<bool>{true, false, true, false}));
  Shelf bad;
  try {
    std::cout << bad.land(b) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "land: " << e.message() << "\n";
  }
  return 0;
}
