#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto leap_day = Shelf(pluss::make_timeline({"2024-02-29T09:00:00Z"}));
  auto out2 = leap_day.tl().shift(1, "years");
  std::cout << out2; std::cout << "\n";
  return 0;
}
