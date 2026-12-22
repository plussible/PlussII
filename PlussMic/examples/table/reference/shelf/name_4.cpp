#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto balance = Shelf(pluss::make_series({100.0, 250.5, 75.25}));
  Shelf bad;
  try {
    auto named_balance = bad.name("balance");
  } catch (const pluss::Error& e) {
    std::cout << "name: " << e.message() << "\n";
  }
  return 0;
}
