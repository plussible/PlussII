#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}), pluss::make_series({true, false, true, true, true}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "solo"}));

  std::cout << values.group().by(region).transform(GroupOp::Sum);
  return 0;
}
