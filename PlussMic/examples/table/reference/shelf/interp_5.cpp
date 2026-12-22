#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  auto sensor = Shelf(pluss::make_series({1.0, nan, nan, 4.0, 5.0}));

  // A NaN is a value, not a missing entry, so interp() leaves it where it is.
  auto untouched = sensor.interp();
  std::cout << untouched << "\n";

  // To fill across NaN holes, mark them missing first (an entry that is already missing stays missing).
  auto marked = Shelf(sensor.as_series(), sensor.notnull().land(sensor.notnan()).as_series());
  auto filled = marked.interp();
  std::cout << filled << "\n";
  return 0;
}
