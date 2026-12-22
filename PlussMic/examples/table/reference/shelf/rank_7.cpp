#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0}));
  Shelf bad;
  try {
    auto out2 = bad.rank(RankTieRule::First);
  } catch (const pluss::Error& e) {
    std::cout << "rank: " << e.message() << "\n";
  }
  return 0;
}
