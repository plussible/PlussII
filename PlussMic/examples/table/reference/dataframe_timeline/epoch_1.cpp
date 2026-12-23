#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "1970-01-01T00:00:00Z",
            "2024-01-01T00:00:10Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().epoch(TimeUnit::Seconds);
  std::cout << out; std::cout << "\n";
  return 0;
}
