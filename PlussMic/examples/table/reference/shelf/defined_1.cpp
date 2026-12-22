#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = scores.defined();
  std::cout << std::boolalpha << out;
  return 0;
}
