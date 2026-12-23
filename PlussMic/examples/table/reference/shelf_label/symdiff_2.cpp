#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto other = Shelf(pluss::make_note({"west", "south"}));
  Shelf bad;
  try {
    auto out = bad.label().symdiff(other);
  } catch (const pluss::Error& e) {
    std::cout << "symdiff: " << e.message() << "\n";
  }
  return 0;
}
