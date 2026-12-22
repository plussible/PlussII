#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto word = Shelf(pluss::make_note({"ab", "xy", "q"}));

  std::cout << prices.rmul(2.0) << "\n" << word.rmul(3.0);
  return 0;
}
