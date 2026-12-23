#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto daily = DataFrame({
      {"date",   Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-02-01T00:00:00Z",
                                             "2024-03-01T00:00:00Z", "2024-04-01T00:00:00Z"}))},
      {"amount", Shelf(pluss::make_series({100.0, 120.0, 90.0, 150.0}))},
      {"cost",   Shelf(pluss::make_series({60.0, 80.0, 55.0, 95.0}))},
  });

  auto chart = daily.plot().line("date", {.features = {.all_features = true}});
  std::cout << "panes: " << chart.panes().size() << "\n";
  return 0;
}
