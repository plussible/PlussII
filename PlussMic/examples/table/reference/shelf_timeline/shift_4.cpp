#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ts = Shelf(pluss::make_timeline({"2024-01-02T00:20:00Z"}));
  auto out4 = ts.tl().shift(-90, "minutes");
  std::cout << out4; std::cout << "\n";
  return 0;
}
