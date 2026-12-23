#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto biz_start = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}));
  auto biz_end = Shelf(pluss::make_timeline({"2024-01-12T00:00:00Z"}));

  TimelineSpanOptions plain;
  plain.unit = TimeUnit::BusinessDays;
  plain.calendar = BusinessCalendar::monfri();
  std::cout << biz_start.tl().span(biz_end, plain);

  TimelineSpanOptions with_holiday;
  with_holiday.unit = TimeUnit::BusinessDays;
  with_holiday.calendar = BusinessCalendar::monfri();
  with_holiday.calendar.holidays.push_back(19731); // 2024-01-09, a Tuesday
  std::cout << biz_start.tl().span(biz_end, with_holiday);
  return 0;
}
