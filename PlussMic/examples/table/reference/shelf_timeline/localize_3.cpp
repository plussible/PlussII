#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto gap = Shelf(pluss::make_timeline({"2024-03-10T02:30:00Z"}));

  TimelineLocalizeOptions options;
  options.tz = "America/New_York";
  options.nonexistent = "shift_forward";
  auto out3 = gap.tl().localize(options);
  std::cout << out3; std::cout << "\n";
  return 0;
}
