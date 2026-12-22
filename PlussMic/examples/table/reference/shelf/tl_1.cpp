#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto dates = Shelf(pluss::make_timeline({
      "2024-01-15T00:00:00Z",
      "2024-06-30T00:00:00Z",
      "2024-12-25T00:00:00Z",
  }));

  auto years = dates.tl().year();
  std::cout << years; std::cout << "\n";
  auto weekdays = dates.tl().weekday_name();
  std::cout << weekdays; std::cout << "\n";
  return 0;
}
