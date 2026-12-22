#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west"}));
  Shelf bad;
  try {
    auto out = bad.group().by(region).transform(GroupOp::Sum);
  } catch (const pluss::Error& e) {
    std::cout << "group: " << e.message() << "\n";
  }
  return 0;
}
