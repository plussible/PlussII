#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  auto named_balance = balance.name("balance");

  std::cout << named_balance.named();

  auto unnamed_again = named_balance.unname();

  std::cout << unnamed_again.named();
  return 0;
}
