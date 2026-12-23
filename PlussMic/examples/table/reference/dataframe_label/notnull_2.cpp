#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_series({10.0, 0.0, 30.0}), pluss::make_series(std::vector<bool>{true, false, true})));
  DataFrame bad;
  try {
    auto out = bad.labels().notnull();
  } catch (const pluss::Error& e) {
    std::cout << "notnull: " << e.message() << "\n";
  }
  return 0;
}
