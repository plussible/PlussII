#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 10.0, 30.0, 20.0, 20.0}));
  auto out = values.mode();
  std::cout << out; std::cout << "\n";
  return 0;
}
