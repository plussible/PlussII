#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto original = Shelf(pluss::make_series({5.0, 12.5, 100.0}));
  auto round_trip = original.log().exp();
  std::cout << round_trip; std::cout << "\n";
  return 0;
}
