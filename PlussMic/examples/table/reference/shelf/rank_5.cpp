#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  auto out5 = with_gap.rank(RankTieRule::Average, RankNullRule::Top);
  std::cout << out5; std::cout << "\n";
  return 0;
}
