#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto regions = DataFrame({
      {"sales", pluss::make_series({100.0, 120.0, 90.0})},
      {"cost",  pluss::make_series({60.0, 80.0, 95.0})},
  }, pluss::make_note({"q1", "q2", "q3"}));
  auto peak_feature = regions.csmax(Axis::Feature);
  std::cout << peak_feature; std::cout << "\n";
  return 0;
}
