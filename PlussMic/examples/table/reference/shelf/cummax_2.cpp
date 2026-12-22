#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(
      pluss::make_series({10.0, 100.0, 30.0, 20.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out2 = readings.cummax();
  std::cout << out2; std::cout << "\n";
  return 0;
}
