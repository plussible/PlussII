#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T14:05:00.300000000Z",
            "2024-06-01T14:05:00.700000000Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().round("S");
  std::cout << out; std::cout << "\n";
  return 0;
}
