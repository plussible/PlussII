#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto plain = Shelf(pluss::make_timeline({"2024-01-30T09:00:00Z"}));
  auto out3 = plain.tl().shift(3, "days");
  std::cout << out3; std::cout << "\n";
  return 0;
}
