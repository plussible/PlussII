#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));
  Shelf bad;
  try {
    std::cout << bad.group().by(region).median();
  } catch (const pluss::Error& e) {
    std::cout << "median: " << e.message() << "\n";
  }
  return 0;
}
