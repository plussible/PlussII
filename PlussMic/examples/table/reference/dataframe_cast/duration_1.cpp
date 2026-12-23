#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"ns",  Shelf(pluss::make_series(std::vector<std::int64_t>{1500000000, 60000000000}, {2}))},
      {"txt", Shelf(pluss::make_note({"2000000000", "-5"}))},
  });

  std::cout << df.cast().duration();
  return 0;
}
