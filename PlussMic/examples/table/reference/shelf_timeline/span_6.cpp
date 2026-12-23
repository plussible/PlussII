#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto anchor_self = Shelf(pluss::make_timeline({"2024-01-31T00:00:00Z"}));
  auto anchor_other = Shelf(pluss::make_timeline({"2024-02-29T00:00:00Z"}));

  TimelineSpanOptions day_of_month; // default anchor
  day_of_month.unit = TimeUnit::Months;
  std::cout << anchor_self.tl().span(anchor_other, day_of_month);

  TimelineSpanOptions month_end;
  month_end.unit = TimeUnit::Months;
  month_end.anchor = TimelineSpanAnchor::MonthEnd;
  std::cout << anchor_self.tl().span(anchor_other, month_end);
  return 0;
}
