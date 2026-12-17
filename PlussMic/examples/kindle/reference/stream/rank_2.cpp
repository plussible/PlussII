#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "Average\n" << data.rank(pluss::table::RankTieRule::Average).to_string() << "\n";
  std::cout << "Lowest\n" << data.rank(pluss::table::RankTieRule::Lowest).to_string() << "\n";
  std::cout << "Highest\n" << data.rank(pluss::table::RankTieRule::Highest).to_string() << "\n";
  std::cout << "First\n" << data.rank(pluss::table::RankTieRule::First).to_string() << "\n";
  std::cout << "Dense\n" << data.rank(pluss::table::RankTieRule::Dense).to_string() << "\n";
  return 0;
}
