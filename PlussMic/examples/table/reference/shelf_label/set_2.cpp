#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}));
  Shelf bad;
  try {
    auto tagged = bad.label().set(
        Shelf(pluss::make_note({"east", "west", "east", "north"})));
  } catch (const pluss::Error& e) {
    std::cout << "set: " << e.message() << "\n";
  }
  return 0;
}
