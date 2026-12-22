#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-03-10T02:30:00Z"}))}}),
  });
  pluss::table::TimelineLocalizeOptions options;
  options.tz = "America/New_York";
  options.nonexistent = "shift_forward";
  std::cout << data.tl().localize(options) << "\n";
  return 0;
}
