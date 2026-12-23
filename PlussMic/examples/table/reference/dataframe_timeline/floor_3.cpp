#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-06-01T14:05:47Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().floor("min");
  std::cout << out; std::cout << "\n";
  return 0;
}
