#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"temp",     Shelf(pluss::make_series({68.5, std::numeric_limits<double>::quiet_NaN(), 71.2}),
                          pluss::make_series({true, false, true}, pluss::ScalarType::Bool))},
      {"humidity", Shelf(pluss::make_series({30.0, 40.0, std::numeric_limits<double>::quiet_NaN()}),
                          pluss::make_series({true, true, false}, pluss::ScalarType::Bool))},
  });
  std::cout << readings; std::cout << "\n";
  readings.fillnull_(0.0);
  std::cout << readings; std::cout << "\n";
  return 0;
}
