#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto grades = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Ada", "Kojo", "Kojo"}))},
      {"term",    Shelf(pluss::make_note({"mid", "final", "mid", "final"}))},
      {"score",   Shelf(pluss::make_series({88.0, 91.0, 84.0, 89.0}))},
  });

  auto keyed = grades.labels().set({"student", "term"}, /*drop_features=*/true, "|");
  DataFrame bad;
  try {
    auto by_term = bad.unstack("term");
  } catch (const pluss::Error& e) {
    std::cout << "unstack: " << e.message() << "\n";
  }
  return 0;
}
