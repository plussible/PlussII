#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.ts().lag_block({1, 2});
  } catch (const pluss::Error& e) {
    std::cout << "lag_block: " << e.message() << "\n";
  }
  return 0;
}
