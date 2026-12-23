#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "1970-01-01T00:00:00.000000000Z",
            "2024-01-01T00:00:10.123456789Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().epoch(TimeUnit::Millis);
  std::cout << out; std::cout << "\n";
  return 0;
}
