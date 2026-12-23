#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto self  = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}))}});
  auto other = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-12T00:00:00Z"}))}});
  std::cout << self; std::cout << "\n";
  std::cout << other; std::cout << "\n";

  TimelineSpanOptions plain;
  plain.unit = TimeUnit::BusinessDays;
  plain.calendar = BusinessCalendar::monfri();
  auto plain_out = self.tl().span(other, plain);
  std::cout << plain_out; std::cout << "\n";

  TimelineSpanOptions with_holiday;
  with_holiday.unit = TimeUnit::BusinessDays;
  with_holiday.calendar = BusinessCalendar::monfri();
  with_holiday.calendar.holidays.push_back(19731); // 2024-01-09, a Tuesday
  auto holiday_out = self.tl().span(other, with_holiday);
  std::cout << holiday_out; std::cout << "\n";
  return 0;
}
