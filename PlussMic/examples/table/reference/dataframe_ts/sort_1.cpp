#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({30.0, 10.0, 20.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-03T00:00:00Z",
          "2024-01-01T00:00:00Z",
          "2024-01-02T00:00:00Z",
      })));
  std::cout << readings; std::cout << "\n";
  auto out = readings.ts().sort();
  std::cout << out; std::cout << "\n";
  return 0;
}
