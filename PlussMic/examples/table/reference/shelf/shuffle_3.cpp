#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto c = scores.shuffle();
  auto d = scores.shuffle();
  // c and d are each some permutation of {10, 20, 30, 40, 50}, independently drawn
  std::cout << d << "\n";
  return 0;
}
