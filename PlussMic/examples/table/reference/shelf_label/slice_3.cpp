#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  try {
    auto bad = tagged.label().slice("missing", "east");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  try {
    auto bad2 = tagged.label().slice("east", "missing");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  try {
    auto bad3 = tagged.label().slice("north", "east");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
