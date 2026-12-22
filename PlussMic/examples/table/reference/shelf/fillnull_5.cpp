#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({10.0, 20.0, 30.0}),
      pluss::make_series(std::vector<bool>{true, false, true}));
  try {
    auto bad = readings.fillnull("not a number");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
