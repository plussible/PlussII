#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tied = Shelf(pluss::make_series({10.0, 10.0, 30.0}));
  auto out3 = tied.csmin();
  std::cout << out3.to_int();
  return 0;
}
