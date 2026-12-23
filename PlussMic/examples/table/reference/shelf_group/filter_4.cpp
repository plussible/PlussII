#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));
  auto keep = pluss::make_series({1.0, 0.0}).gt(0.5);
  Shelf bad;
  try {
       // one flag per group, in group order

    std::cout << bad.group().by(region).filter(keep);
  } catch (const pluss::Error& e) {
    std::cout << "filter: " << e.message() << "\n";
  }
  return 0;
}
