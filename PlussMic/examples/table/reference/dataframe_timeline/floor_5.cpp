#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-01-15T03:00:00Z"}))}});

  auto local = events.tl().tz("America/New_York");
  std::cout << local; std::cout << "\n";

  auto out = local.tl().floor("D");
  std::cout << out; std::cout << "\n";
  return 0;
}
