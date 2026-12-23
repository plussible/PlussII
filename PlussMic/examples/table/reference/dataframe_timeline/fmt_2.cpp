#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-01-31T09:15:30.123456789Z"}))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().fmt("%Y-%m-%dT%H:%M:%S.%f%z");
  std::cout << out; std::cout << "\n";
  return 0;
}
