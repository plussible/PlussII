#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"sensor_id", Shelf(pluss::make_note({"A", "A", "B", "B"}))},
       {"temp",      Shelf(pluss::make_series({10.0, 20.0, 5.0, 8.0}))},
       {"humidity",  Shelf(pluss::make_series({40.0, 42.0, 55.0, 50.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z",
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"})));
  std::cout << readings; std::cout << "\n";

  auto groups = readings.features("sensor_id");
  auto out = readings.features({"temp", "humidity"}).ts({.group = groups}).window("2d").mean("humidity");
  std::cout << out; std::cout << "\n";
  return 0;
}
