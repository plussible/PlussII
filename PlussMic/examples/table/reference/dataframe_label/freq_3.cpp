#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"sales", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_series({10.0, 10.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, false})));
  std::cout << readings; std::cout << "\n";

  auto without_null = readings.labels().freq();
  std::cout << without_null; std::cout << "\n";

  auto with_null = readings.labels().freq(0, false);
  std::cout << with_null; std::cout << "\n";
  return 0;
}
