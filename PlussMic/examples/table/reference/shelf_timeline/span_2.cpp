#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto start = Shelf(pluss::make_timeline({"2024-01-31T00:00:00Z"}));
  auto end = Shelf(pluss::make_timeline({"2024-02-01T00:00:00Z"}));

  TimelineSpanOptions months;
  months.unit = TimeUnit::Months;
  months.mode = TimelineSpanMode::Complete;
  std::cout << start.tl().span(end, months);

  months.mode = TimelineSpanMode::Boundary;
  std::cout << start.tl().span(end, months);
  return 0;
}
