#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_series({10.0, 20.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, false})));
  DataFrame bad;
  try {
    std::cout << bad.labels().monotonic();
  } catch (const pluss::Error& e) {
    std::cout << "monotonic: " << e.message() << "\n";
  }
  return 0;
}
