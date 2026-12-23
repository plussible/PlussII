#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto reading = Shelf(pluss::make_timeline({"2024-11-03T01:30:00Z"}));

  TimelineLocalizeOptions fold0;
  fold0.tz = "America/New_York";
  fold0.fold = 0;
  std::cout << reading.tl().localize(fold0).tl().epoch(TimeUnit::Seconds);

  TimelineLocalizeOptions fold1;
  fold1.tz = "America/New_York";
  fold1.fold = 1;
  std::cout << reading.tl().localize(fold1).tl().epoch(TimeUnit::Seconds);
  return 0;
}
