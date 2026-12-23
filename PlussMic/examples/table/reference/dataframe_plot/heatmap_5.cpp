#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"temp_c",     Shelf(pluss::make_series({18.0, 21.0, 25.0, 19.0}))},
      {"humidity_%", Shelf(pluss::make_series({60.0, 55.0, 40.0, 65.0}))},
      {"day",        Shelf(pluss::make_note(std::vector<std::string>{"Mon", "Tue", "Wed", "Thu"}))},
  });
  auto chart = readings.plot().heatmap({});
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
