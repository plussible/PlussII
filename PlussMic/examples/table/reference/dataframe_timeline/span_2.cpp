#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto start = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-31T00:00:00Z"}))}});
  auto end   = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-02-01T00:00:00Z"}))}});

  TimelineSpanOptions months;
  months.unit = TimeUnit::Months;
  months.mode = TimelineSpanMode::Complete;
  auto complete = start.tl().span(end, months);
  std::cout << complete; std::cout << "\n";

  months.mode = TimelineSpanMode::Boundary;
  auto boundary = start.tl().span(end, months);
  std::cout << boundary; std::cout << "\n";
  return 0;
}
