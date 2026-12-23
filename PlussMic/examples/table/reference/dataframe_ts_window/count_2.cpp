#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"sensor_id", Shelf(pluss::make_note({"A", "A", "A", "B", "B", "B"}))},
       {"status",    Shelf(pluss::make_note({"ok", "ok", "warn", "ok", "warn", "ok"}))},
       {"value",     Shelf(pluss::make_series({10.0, 20.0, 15.0, 5.0, 8.0, 12.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-04T00:00:00Z",
          "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z", "2024-01-06T00:00:00Z"})));
  std::cout << readings; std::cout << "\n";

  auto groups = readings.features("sensor_id");
  auto out = readings.ts({.group = groups}).window("2d").count("status");
  std::cout << out; std::cout << "\n";
  return 0;
}
