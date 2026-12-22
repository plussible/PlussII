#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto a = scores.shuffle(99);
  auto b = scores.shuffle(99);
  std::cout << (a.as_series().host<double>() == b.as_series().host<double>());
  return 0;
}
