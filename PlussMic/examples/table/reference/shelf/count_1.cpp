#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(
      pluss::make_series({1.0, 2.0, 3.0, 4.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out = readings.count();
  std::cout << out.to_int();
  return 0;
}
