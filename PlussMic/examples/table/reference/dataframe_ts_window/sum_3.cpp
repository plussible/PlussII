#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({10.0, 20.0, 15.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-03T00:00:00Z", "2024-01-04T00:00:00Z"})));

  try {
    auto windowed = readings.ts().window("2d");
  } catch (const pluss::Error& e) {
    std::cout << std::string(e.message()).substr(0, 56) << "\n";
  }
  return 0;
}
