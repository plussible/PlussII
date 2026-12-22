#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto trailing = Shelf(pluss::make_series({
      30.0,
      0.0,
      0.0}), pluss::make_series(std::vector<bool>{true, false, false}));
  Shelf bad;
  try {
    auto out3 = bad.bfill();
  } catch (const pluss::Error& e) {
    std::cout << "bfill: " << e.message() << "\n";
  }
  return 0;
}
