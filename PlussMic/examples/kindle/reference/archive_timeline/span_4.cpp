#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z", "2024-02-29T23:45:00Z"}))}}),
      Catalog({{"when", Stream(pluss::make_timeline({"2025-03-01T00:00:00Z", "2025-12-31T12:00:00Z"}))}}),
  });
  const auto other = pluss::make_timeline({"2024-01-01T00:00:00Z"});
  pluss::table::TimelineSpanOptions options;
  options.unit = pluss::table::TimeUnit::Months;
  options.mode = pluss::table::TimelineSpanMode::Boundary;
  std::cout << data.tl().span(other, options) << "\n";
  return 0;
}
