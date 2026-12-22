#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cond_a = Shelf(pluss::make_series({true, true}, pluss::ScalarType::Bool));
  auto cond_b = Shelf(pluss::make_series({true, false}, pluss::ScalarType::Bool));

  auto choice_a = DataFrame({
      {"tag", pluss::make_note({"A", "A"})},
  }, pluss::make_note({"c1", "c2"}));

  auto choice_b = DataFrame({
      {"tag", pluss::make_note({"B", "B"})},
  }, pluss::make_note({"c1", "c2"}));

  auto fallback = DataFrame({
      {"tag", pluss::make_note({"D", "D"})},
  }, pluss::make_note({"c1", "c2"}));

  auto a_first = DataFrame::select({cond_a, cond_b}, {choice_a, choice_b}, fallback);
  std::cout << a_first; std::cout << "\n";
  auto b_first = DataFrame::select({cond_b, cond_a}, {choice_b, choice_a}, fallback);
  std::cout << b_first; std::cout << "\n";
  return 0;
}
