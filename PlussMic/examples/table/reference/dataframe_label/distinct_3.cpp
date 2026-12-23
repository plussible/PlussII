#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({100.0, 150.0, 200.0, 90.0, 50.0}))}},
      Shelf(pluss::make_series({10.0, 0.0,
                                 20.0, 0.0, 10.0}), pluss::make_series(std::vector<bool>{true, false, true, false, true})));
  DataFrame bad;
  try {
    auto without_null = bad.labels().distinct();
  } catch (const pluss::Error& e) {
    std::cout << "distinct: " << e.message() << "\n";
  }
  return 0;
}
