#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto b = Shelf(pluss::make_series({15.0, 10.0, 35.0}));

  auto out = a.matmul(b);
  std::cout << out; std::cout << "\n";
  return 0;
}
