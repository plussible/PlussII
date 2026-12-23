#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame({
      {"group", Shelf(pluss::make_note({"A", "A", "B", "B"}))},
      {"load",  Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}))},
  });
  try {
    auto out3 = readings.features({"load"}).ts().grouped(2);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
