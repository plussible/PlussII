#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T14:05:00.250000000Z",
            "2024-06-01T14:05:01.000000000Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().ceil("S");
  std::cout << out; std::cout << "\n";
  return 0;
}
