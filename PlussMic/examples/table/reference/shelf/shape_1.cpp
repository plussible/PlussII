#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto numbers = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto [rows, cols] = numbers.shape();
  std::cout << rows << " x " << cols;
  return 0;
}
