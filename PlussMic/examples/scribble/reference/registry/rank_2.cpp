#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  for (auto ties : {pluss::table::RankTieRule::Average, pluss::table::RankTieRule::Lowest, pluss::table::RankTieRule::Highest, pluss::table::RankTieRule::First, pluss::table::RankTieRule::Dense}) {
    std::cout << data.rank(ties).tracks("score") << "\n";
  }
  return 0;
}
