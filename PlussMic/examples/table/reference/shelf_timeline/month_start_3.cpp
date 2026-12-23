#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2023-03-01T00:00:00Z", "2024-07-06T14:00:00Z", "2024-01-31T09:15:30Z"}));
  auto out = events.tl().month_start();
  std::cout << out; std::cout << "\n";
  return 0;
}
