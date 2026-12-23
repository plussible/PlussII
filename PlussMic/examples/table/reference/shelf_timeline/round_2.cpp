#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tie = Shelf(pluss::make_timeline({"2024-06-01T09:30:00Z"}));
  auto out2 = tie.tl().round("H");
  std::cout << out2; std::cout << "\n";
  return 0;
}
