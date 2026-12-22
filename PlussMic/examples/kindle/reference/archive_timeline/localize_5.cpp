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
  try {
    std::cout << data.tl().localize(options) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "localize: " << e.message() << "\n";
  }
  return 0;
}
