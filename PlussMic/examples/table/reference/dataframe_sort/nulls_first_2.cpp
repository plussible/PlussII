#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"sales", Shelf(pluss::make_series({120.0, 100.0, 90.0}),
                       pluss::make_series(std::vector<bool>{true, false, true}))},
  });

  auto default_out = df.sort().by("sales").yield();
  DataFrame bad;
  try {
    auto out = bad.sort().by("sales").nulls_first().yield();
  } catch (const pluss::Error& e) {
    std::cout << "nulls_first: " << e.message() << "\n";
  }
  return 0;
}
