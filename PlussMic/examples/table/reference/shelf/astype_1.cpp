#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto flags = Shelf(pluss::make_series({1.0, 0.0, 1.0}));

  auto out = flags.astype(pluss::codem::ScalarType::Bool);
  std::cout << out; std::cout << "\n";
  return 0;
}
