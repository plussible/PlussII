#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto starts = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T00:00:00Z",
            "2024-02-29T00:00:00Z",
            "2024-01-01T00:00:00Z",
        }))}});
  auto ends = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-02-01T00:00:00Z",
            "2025-02-28T00:00:00Z",
            "2024-01-05T00:00:00Z",
        }))}});
  std::cout << starts; std::cout << "\n";
  std::cout << ends; std::cout << "\n";

  auto out = starts.tl().span(ends, TimeUnit::Days);
  std::cout << out; std::cout << "\n";
  return 0;
}
