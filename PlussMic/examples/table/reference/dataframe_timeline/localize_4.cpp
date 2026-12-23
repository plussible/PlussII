#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto reading = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-03-10T02:30:00Z"}))}});

  TimelineLocalizeOptions options;
  options.tz = "America/New_York";

  try {
    auto out = reading.tl().localize(options);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
