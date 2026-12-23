#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-07-15T09:15:30Z",
  }));
  auto out = events.tl().tz("America/New_York");
  auto back_to_utc = out.tl().tz("UTC");
  std::cout << back_to_utc; std::cout << "\n";
  return 0;
}
