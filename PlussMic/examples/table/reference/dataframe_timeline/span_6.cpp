#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto self  = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-31T00:00:00Z"}))}});
  auto other = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-02-29T00:00:00Z"}))}});
  std::cout << self; std::cout << "\n";
  std::cout << other; std::cout << "\n";

  TimelineSpanOptions day_of_month; // default anchor
  day_of_month.unit = TimeUnit::Months;
  auto strict_out = self.tl().span(other, day_of_month);
  std::cout << strict_out; std::cout << "\n";

  TimelineSpanOptions month_end;
  month_end.unit = TimeUnit::Months;
  month_end.anchor = TimelineSpanAnchor::MonthEnd;
  auto month_end_out = self.tl().span(other, month_end);
  std::cout << month_end_out; std::cout << "\n";
  return 0;
}
