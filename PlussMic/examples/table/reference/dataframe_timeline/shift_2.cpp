#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-02-29T09:00:00Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().shift(1, "years");
  std::cout << out; std::cout << "\n";
  return 0;
}
