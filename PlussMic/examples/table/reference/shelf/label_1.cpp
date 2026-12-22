#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  auto labels = scores.label().values();
  std::cout << labels; std::cout << "\n";

  auto has_explicit = scores.label().has();
  std::cout << has_explicit; std::cout << "\n";
  return 0;
}
