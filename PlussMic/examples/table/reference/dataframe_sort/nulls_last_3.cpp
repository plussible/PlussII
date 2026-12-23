#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"sales", Shelf(pluss::make_series({90.0, 100.0, 120.0}),
                       pluss::make_series(std::vector<bool>{true, false, true}))},
  });

  auto out = df.sort().by("sales").nulls_last().yield();
  std::cout << out; std::cout << "\n";
  return 0;
}
