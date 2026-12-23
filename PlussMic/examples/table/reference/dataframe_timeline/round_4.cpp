#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T11:59:00Z",
            "2024-06-01T12:01:00Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().round("D");
  std::cout << out; std::cout << "\n";
  return 0;
}
