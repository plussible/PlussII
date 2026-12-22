#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto factors = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  auto out = factors.cumprod();
  std::cout << out; std::cout << "\n";
  return 0;
}
