#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(pluss::make_series({1.0, 2.0, 3.0}))
      .label().set(Shelf(pluss::make_series(
          {10.0, 0.0, 30.0}), pluss::make_series(std::vector<bool>{true, false, true})));
  Shelf bad;
  try {
    auto filled = bad.label().fillnull(0.0);
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
