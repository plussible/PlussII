#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto grades = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Ada", "Kojo", "Kojo"}))},
      {"term",    Shelf(pluss::make_note({"mid", "final", "mid", "final"}))},
      {"score",   Shelf(pluss::make_series({88.0, 91.0, 84.0, 89.0}))},
  });
  std::cout << grades; std::cout << "\n";
  auto keyed = grades.labels().set({"student", "term"}, /*drop_features=*/true, "|");
  auto by_term = keyed.unstack("term");
  std::cout << by_term; std::cout << "\n";
  return 0;
}
