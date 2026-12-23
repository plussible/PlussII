#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  try {
    auto bad = values.ts().rolling_block({});
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
