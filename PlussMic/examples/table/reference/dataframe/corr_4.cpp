#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto corr_base = DataFrame({
      {"x", pluss::make_series({1.0, 2.0, 3.0, 4.0})},
      {"y", pluss::make_series({2.0, 4.0, 6.0, 8.0})},
      {"z", pluss::make_series({4.0, 1.0, 3.0, 2.0})},
      {"city", pluss::make_note({"A", "B", "C", "D"})},
  });
  auto out = corr_base.features({"x", "z"}).corr(DataFrame::CorrMethod::KendallTau, false);
  std::cout << out; std::cout << "\n";
  return 0;
}
