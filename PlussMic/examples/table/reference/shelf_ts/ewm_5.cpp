#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  try {
    auto bad = with_gap.ts().ewm(0.5, WindowStatistic::Mean, false);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
