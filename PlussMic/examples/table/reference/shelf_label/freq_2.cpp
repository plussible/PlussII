#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide = Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))
                  .label().set(Shelf(pluss::make_note(
                      {"east", "west", "east", "north", "east", "south"})));

  std::cout << wide.label().freq(2);
  return 0;
}
