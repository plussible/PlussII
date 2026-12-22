#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tied = Shelf(pluss::make_series({30.0, 30.0, 10.0}));
  auto out3 = tied.csmax();
  std::cout << out3.to_int();
  return 0;
}
