#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto days = Shelf(pluss::make_timeline({"2024-03-14T09:30:00Z", "2024-12-25T00:00:00Z"}));
  auto values = Shelf(pluss::make_series({1.0, 2.0}));

  std::cout << values.ts().calendar(days);
  return 0;
}
