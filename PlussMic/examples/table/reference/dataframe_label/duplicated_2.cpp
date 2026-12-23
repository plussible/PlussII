#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "east", "west", "west"}))},
       {"city",   Shelf(pluss::make_note({"Boston", "NYC", "LA", "SF"}))},
       {"sales",  Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  auto grouped = readings.labels().set(std::vector<std::string_view>{"region", "city"}, true, "/");

  auto out2 = grouped.labels().duplicated(std::vector<std::string_view>{"region"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
