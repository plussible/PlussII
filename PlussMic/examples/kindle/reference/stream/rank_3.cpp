#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << "Keep\n" << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Keep).to_string() << "\n";
  std::cout << "Top\n" << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Top).to_string() << "\n";
  std::cout << "Bottom\n" << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Bottom).to_string() << "\n";
  return 0;
}
