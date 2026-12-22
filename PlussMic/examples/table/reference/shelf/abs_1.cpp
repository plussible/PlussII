#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto deltas = Shelf(pluss::make_series({-2.5, 0.0, 3.5}));
  auto out = deltas.abs();
  std::cout << out; std::cout << "\n";
  return 0;
}
