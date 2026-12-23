#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto key = Shelf(pluss::make_note({"x", "y", "x", "y", "x"}), pluss::make_series({true, true, false, true, true}));

  std::cout << sales.group().by(key).count();
  return 0;
}
