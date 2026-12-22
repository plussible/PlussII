#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto flags = Shelf(pluss::make_series(std::vector<bool>{true, false, true}));
  auto out = flags.any();
  std::cout << out.to_str();
  return 0;
}
