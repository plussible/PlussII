#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  Shelf bad;
  try {
    auto out = bad.ts().fill_gaps();
  } catch (const pluss::Error& e) {
    std::cout << "fill_gaps: " << e.message() << "\n";
  }
  return 0;
}
