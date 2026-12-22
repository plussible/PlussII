#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto official = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  auto nearly_official = DataFrame({
      {"quiz",  pluss::make_series({84.0000001, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out_exact = official.equals(nearly_official);
  std::cout << std::boolalpha << out_exact << "\n";

  auto out_tolerant = official.equals(nearly_official, /* atol = */ 1e-6, /* rtol = */ 0.0);
  std::cout << std::boolalpha << out_tolerant;
  return 0;
}
