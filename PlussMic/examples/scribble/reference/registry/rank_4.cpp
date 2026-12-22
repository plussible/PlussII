#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  for (auto nulls : {pluss::table::RankNullRule::Keep, pluss::table::RankNullRule::Top, pluss::table::RankNullRule::Bottom}) {
    std::cout << data.rank(pluss::table::RankTieRule::Average, nulls).tracks("score") << "\n";
  }
  return 0;
}
