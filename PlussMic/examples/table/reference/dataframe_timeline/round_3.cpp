#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "2024-06-01T14:05:29Z",
            "2024-06-01T14:05:31Z",
        }))}});
  std::cout << events; std::cout << "\n";

  auto out = events.tl().round("min");
  std::cout << out; std::cout << "\n";
  return 0;
}
