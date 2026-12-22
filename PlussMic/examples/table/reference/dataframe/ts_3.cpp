#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"load", Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  std::cout << readings.features({"load"}).ts().lag(-1) << "\n";
  return 0;
}
