#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = DataFrame({
      {"units", pluss::make_series({2.0, 5.0, 1.0})},
      {"price", pluss::make_series({10.0, 20.0, 30.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto per_feature_scale = Shelf(pluss::make_series({10.0, 0.9})); // units x10, price x0.9
  auto out = prices.mul(per_feature_scale);
  std::cout << out; std::cout << "\n";
  return 0;
}
