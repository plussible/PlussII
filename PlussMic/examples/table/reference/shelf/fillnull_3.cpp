#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline(
      {"2024-01-01T00:00:00Z", "2024-02-01T00:00:00Z", "2024-03-01T00:00:00Z"}),
      pluss::make_series(std::vector<bool>{true, false, true}));
  auto out3 = events.fillnull(pluss::make_timeline({"2000-01-01T00:00:00Z"}));
  std::cout << out3; std::cout << "\n";
  return 0;
}
