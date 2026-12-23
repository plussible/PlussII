#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"value", Shelf(pluss::make_series({1.0, 2.0}))}},
      Shelf(pluss::make_timeline({
          "2024-03-14T09:30:00Z", "2024-12-25T00:00:00Z"})));
  DataFrame bad;
  try {
    auto out = bad.ts().calendar();
  } catch (const pluss::Error& e) {
    std::cout << "calendar: " << e.message() << "\n";
  }
  return 0;
}
