#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events_named = DataFrame(
      {{"event_time", Shelf(pluss::make_timeline({
            "2024-03-14T09:30:00Z", "2024-12-25T00:00:00Z"}))},
       {"value", Shelf(pluss::make_series({1.0, 2.0}))}});
  std::cout << events_named; std::cout << "\n";

  auto out2 = events_named.ts().calendar("event_time");
  std::cout << out2; std::cout << "\n";
  return 0;
}
