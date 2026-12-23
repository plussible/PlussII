#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto single = Shelf(pluss::make_timeline({"2024-06-01T14:05:00Z"}));
  auto out3 = single.tl().period("days");
  std::cout << out3; std::cout << "\n";
  return 0;
}
