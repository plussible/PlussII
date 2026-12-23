#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto days = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}));
  auto lengths = Shelf(pluss::duration::nanos(std::vector<std::int64_t>{1500000000, -2000000000}, {2}));

  std::cout << days.cast().series();
  std::cout << lengths.cast().series();
  return 0;
}
