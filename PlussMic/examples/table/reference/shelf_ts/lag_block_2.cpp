#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  try {
    auto bad = load.ts().lag_block({});
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
