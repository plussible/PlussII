#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));

  std::cout << sales.group().by(region).transform({ShelfGroupSpec{"mean", GroupOp::Mean}, ShelfGroupSpec{"max", GroupOp::Max}});
  return 0;
}
