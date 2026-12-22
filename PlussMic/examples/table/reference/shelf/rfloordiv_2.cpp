#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto amounts = Shelf(pluss::make_series({17.0, 26.0, 33.0}));
  auto multiples = Shelf(pluss::make_series({50.0, 80.0, 90.0}));
  auto out_pair = amounts.rfloordiv(multiples);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
