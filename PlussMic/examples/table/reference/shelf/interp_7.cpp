#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto leading = Shelf(pluss::make_series({
      0.0,
      0.0,
      30.0}), pluss::make_series(std::vector<bool>{false, false, true}));
  Shelf bad;
  try {
    auto out3 = bad.interp();
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
