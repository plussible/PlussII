#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto clean = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out6 = clean.rank(RankTieRule::Average, RankNullRule::Keep, true, true);
  std::cout << out6; std::cout << "\n";
  return 0;
}
