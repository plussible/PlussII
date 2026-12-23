#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"region", Shelf(pluss::make_note({"North", "North", "South", "South"}))},
      {"status", Shelf(pluss::make_note(
          {"x", "x", "bad", "good"}),
          pluss::make_series(std::vector<bool>{false, false, true, true}))},
  });
  std::cout << readings; std::cout << "\n";

  auto out = readings.group().by({"region"}).mode_ties("status");
  std::cout << out; std::cout << "\n";
  return 0;
}
