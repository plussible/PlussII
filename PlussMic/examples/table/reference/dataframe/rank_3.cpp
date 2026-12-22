#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen", "Dede"})},
      {"score",   pluss::make_series({80.0, 95.0, 80.0, 60.0})},
  });
  DataFrame bad;
  try {
    auto ranked_first = bad.rank(RankTieRule::First);
  } catch (const pluss::Error& e) {
    std::cout << "rank: " << e.message() << "\n";
  }
  return 0;
}
