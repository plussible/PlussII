#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto exact = Shelf(pluss::make_timeline({"2024-06-01T14:05:01.000000000Z"}));
  auto out2 = exact.tl().ceil("S");
  std::cout << out2; std::cout << "\n";
  return 0;
}
