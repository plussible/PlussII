#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings_named = DataFrame(
      {{"reading_time", Shelf(pluss::make_timeline({
            "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-04T00:00:00Z"}))},
       {"value", Shelf(pluss::make_series({100.0, 102.0, 110.0}))}});
  std::cout << readings_named; std::cout << "\n";

  auto out2 = readings_named.ts().insert_gaps("reading_time", "D");
  std::cout << out2; std::cout << "\n";
  return 0;
}
