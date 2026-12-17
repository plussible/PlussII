#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Keep, false) << "\n";
  std::cout << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Keep, true, true) << "\n";
  return 0;
}
