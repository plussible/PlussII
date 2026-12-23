#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto reading = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-06-01T10:00:00Z"}))}});

  TimelineLocalizeOptions options;
  options.tz = "Europe/London";
  auto out = reading.tl().localize(options);
  std::cout << out; std::cout << "\n";

  auto before_epoch = reading.tl().epoch(TimeUnit::Seconds);
  auto after_epoch = out.tl().epoch(TimeUnit::Seconds);
  std::cout << before_epoch; std::cout << "\n";
  std::cout << after_epoch; std::cout << "\n";
  return 0;
}
