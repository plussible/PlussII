#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T09:15:30Z",
            "2024-07-15T09:15:30Z",
        }))}});

  TimelineLocalizeOptions options;
  options.tz = "America/New_York";
  DataFrame bad;
  try {
    auto out = bad.tl().localize(options);
  } catch (const pluss::Error& e) {
    std::cout << "localize: " << e.message() << "\n";
  }
  return 0;
}
