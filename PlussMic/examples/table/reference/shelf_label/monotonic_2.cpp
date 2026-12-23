#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_repeat = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                          .label().set(Shelf(pluss::make_note({"east", "east", "north", "west"})));

  std::cout << with_repeat.label().monotonic();
  std::cout << with_repeat.label().monotonic(true, true);
  return 0;
}
