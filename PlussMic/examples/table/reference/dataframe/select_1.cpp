#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto customers = DataFrame({
      {"usage", pluss::make_series({10.0, 250.0, 80.0, 500.0, 30.0})},
  }, pluss::make_note({"c1", "c2", "c3", "c4", "c5"}));

  std::cout << customers; std::cout << "\n";
  auto tier_high = Shelf(pluss::make_series(
      {false, true, false, true, false}, pluss::ScalarType::Bool));
  auto tier_mid = Shelf(pluss::make_series(
      {false, true, true, true, false}, pluss::ScalarType::Bool));

  auto premium = DataFrame({
      {"rate", pluss::make_series({0.05, 0.05, 0.05, 0.05, 0.05})},
      {"fee",  pluss::make_series({0.0, 0.0, 0.0, 0.0, 0.0})},
  }, pluss::make_note({"c1", "c2", "c3", "c4", "c5"}));

  auto standard = DataFrame({
      {"rate", pluss::make_series({0.08, 0.08, 0.08, 0.08, 0.08})},
      {"fee",  pluss::make_series({2.0, 2.0, 2.0, 2.0, 2.0})},
  }, pluss::make_note({"c1", "c2", "c3", "c4", "c5"}));

  auto basic = DataFrame({
      {"rate", pluss::make_series({0.12, 0.12, 0.12, 0.12, 0.12})},
      {"fee",  pluss::make_series({5.0, 5.0, 5.0, 5.0, 5.0})},
  }, pluss::make_note({"c1", "c2", "c3", "c4", "c5"}));

  auto billing = DataFrame::select({tier_high, tier_mid}, {premium, standard}, basic);
  std::cout << billing; std::cout << "\n";
  return 0;
}
