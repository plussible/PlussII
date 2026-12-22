#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  Shelf bad;
  try {
    auto out3 = bad.shift(0);
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
