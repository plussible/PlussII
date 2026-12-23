#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T09:15:30Z",
            "2024-07-15T09:15:30Z",
        }))}});
  std::cout << events; std::cout << "\n";

  TimelineLocalizeOptions options;
  options.tz = "America/New_York";
  auto out = events.tl().localize(options);
  std::cout << out; std::cout << "\n";

  auto before_epoch = events.tl().epoch(TimeUnit::Seconds);
  auto after_epoch = out.tl().epoch(TimeUnit::Seconds);
  std::cout << before_epoch; std::cout << "\n";
  std::cout << after_epoch; std::cout << "\n";
  return 0;
}
