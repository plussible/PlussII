#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(
      pluss::make_series({10.0, 100.0, 30.0, 20.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out3 = readings.cummax(false);
  std::cout << out3; std::cout << "\n";
  return 0;
}
