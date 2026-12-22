#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({9.0, 10.0, 11.0}));
  auto out_values = values.eq("10");
  std::cout << out_values; std::cout << "\n";
  return 0;
}
