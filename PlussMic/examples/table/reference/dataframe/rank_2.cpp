#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen", "Dede"})},
      {"score",   pluss::make_series({80.0, 95.0, 80.0, 60.0})},
  });
  auto ranked_first = scores.rank(RankTieRule::First);
  std::cout << ranked_first; std::cout << "\n";
  return 0;
}
