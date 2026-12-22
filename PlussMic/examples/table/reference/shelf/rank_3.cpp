#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0}));
  auto out3 = scores.rank(RankTieRule::Dense);
  std::cout << out3; std::cout << "\n";
  return 0;
}
