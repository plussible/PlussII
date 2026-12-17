#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Keep, false).to_string() << "\n";
  std::cout << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Keep, true, true).to_string() << "\n";
  return 0;
}
