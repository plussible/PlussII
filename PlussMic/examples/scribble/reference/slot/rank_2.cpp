#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "Average\n" << data.rank(pluss::table::RankTieRule::Average) << "\n";
  std::cout << "Lowest\n" << data.rank(pluss::table::RankTieRule::Lowest) << "\n";
  std::cout << "Highest\n" << data.rank(pluss::table::RankTieRule::Highest) << "\n";
  std::cout << "First\n" << data.rank(pluss::table::RankTieRule::First) << "\n";
  std::cout << "Dense\n" << data.rank(pluss::table::RankTieRule::Dense) << "\n";
  return 0;
}
