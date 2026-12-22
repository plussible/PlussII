#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto people = DataFrame({
      {"age",     Shelf(pluss::make_series({41, 29, 35}))},
      {"job",     Shelf(pluss::make_note({"admin", "tech", "retired"}))},
      {"balance", Shelf(pluss::make_series({900.0, 0.0, 1200.0}), pluss::make_series(std::vector<bool>{true, false, true}))},
  });

  try {
      auto flipped = people.transpose();
  } catch (const pluss::Error& e) {
      std::cout << e.message();
  }
  std::cout << people.features({"age", "balance"}).transpose();
  return 0;
}
