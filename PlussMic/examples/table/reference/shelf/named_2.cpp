#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  auto named_balance = balance.name("balance");

  std::cout << named_balance.named();

  if (named_balance.named()) {
    std::cout << named_balance.name();
  }
  return 0;
}
