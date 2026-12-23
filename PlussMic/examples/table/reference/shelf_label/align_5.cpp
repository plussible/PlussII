#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto same_length = Shelf(pluss::make_note({"a", "b", "c", "d"}));
  Shelf bad;
  try {
    auto out = bad.label().align(same_length);
  } catch (const pluss::Error& e) {
    std::cout << "align: " << e.message() << "\n";
  }
  return 0;
}
