#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto official = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  auto changed = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 83.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out_changed = official.equals(changed);
  std::cout << std::boolalpha << out_changed;
  return 0;
}
