#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  auto still_unnamed = balance.unname();

  std::cout << still_unnamed.named();
  return 0;
}
