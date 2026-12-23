#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T09:47:12Z",
            "2024-06-01T14:05:00Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().floor("H");
  std::cout << out; std::cout << "\n";
  return 0;
}
