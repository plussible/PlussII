#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-07-15T09:15:30Z",
  }));

  TimelineLocalizeOptions options;
  options.tz = "America/New_York";
  auto out = events.tl().localize(options);
  std::cout << out; std::cout << "\n";

  std::cout << events.tl().epoch(TimeUnit::Seconds);
  std::cout << out.tl().epoch(TimeUnit::Seconds);
  return 0;
}
