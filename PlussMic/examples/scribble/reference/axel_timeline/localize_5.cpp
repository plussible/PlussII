#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-03-10T02:30:00Z"}))}}),
  });
  pluss::table::TimelineLocalizeOptions options;
  options.tz = "America/New_York";
  try {
    std::cout << data.tl().localize(options).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "localize: " << e.message() << "\n";
  }
  return 0;
}
