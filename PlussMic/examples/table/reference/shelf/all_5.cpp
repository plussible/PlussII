#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto flags = Shelf(pluss::make_series(std::vector<bool>{true, false, true}));
  Shelf bad;
  try {
    auto out = bad.all();
  } catch (const pluss::Error& e) {
    std::cout << "all: " << e.message() << "\n";
  }
  return 0;
}
