#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto flags = Shelf(pluss::make_series(std::vector<bool>{true, false, true}));
  Shelf bad;
  try {
    auto out = bad.any();
  } catch (const pluss::Error& e) {
    std::cout << "any: " << e.message() << "\n";
  }
  return 0;
}
