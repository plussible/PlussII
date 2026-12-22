#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west"}));

  auto out = sales.group().by(region).agg({ShelfGroupSpec{"total", GroupOp::Sum}});
  std::cout << out; std::cout << "\n";
  return 0;
}
