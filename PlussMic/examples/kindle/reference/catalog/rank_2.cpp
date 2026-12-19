#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  for (auto ties : {pluss::table::RankTieRule::Average, pluss::table::RankTieRule::Lowest, pluss::table::RankTieRule::Highest, pluss::table::RankTieRule::First, pluss::table::RankTieRule::Dense}) {
    std::cout << data.rank(ties).keys("score") << "\n";
  }
  return 0;
}
