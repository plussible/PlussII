#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T14:05:00Z",
            "2024-06-03T00:00:00Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().ceil("D");
  std::cout << out; std::cout << "\n";
  return 0;
}
