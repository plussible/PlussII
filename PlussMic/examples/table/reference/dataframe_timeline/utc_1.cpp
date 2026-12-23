#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-01-31T09:15:30Z",
            "2024-07-15T09:15:30Z",
        }))}});
  auto ny = events.tl().tz("America/New_York");
  std::cout << ny; std::cout << "\n";

  auto out = ny.tl().utc();
  std::cout << out; std::cout << "\n";
  return 0;
}
