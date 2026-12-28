#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  // Daily dates over three years, written as YYYYMMDD integers and read as dates.
  std::vector<double> days;
  std::vector<double> level;
  for (int year = 2000; year <= 2002; ++year) {
    for (int day = 1; day <= 28; ++day) {
      days.push_back(year * 10000.0 + 100.0 + day);
      level.push_back(static_cast<double>(days.size() % 7));
    }
  }
  auto series = DataFrame({{"date", Shelf(pluss::make_series(days))}, {"level", Shelf(pluss::make_series(level))}});
  series.set("date") = series.features("date").cast().timeline();

  const auto print_ticks = [](const char* title, const pluss::pl::Studio& chart) {
    std::cout << title << ":";
    for (const auto& label : chart.panes().front().x_axis().ticks->labels) {
      std::cout << " " << label;
    }
    std::cout << "\n";
  };

  // The dates themselves, spread over the axis: the default.
  print_ticks("Full", series.plot().line("date", "level"));

  // One tick at the start of each year, named by the year.
  print_ticks("Year", series.plot({.datetime_label_view = DateTimeLabelView::Year}).line("date", "level"));

  // Three years fit under the limit, so the year ticks are all kept; a lower limit spaces them out.
  print_ticks("Year, at most 2 ticks", series.plot({.datetime_label_view = DateTimeLabelView::Year, .max_labeled_ticks = 2}).line("date", "level"));
  return 0;
}
