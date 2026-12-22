#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"math",    pluss::make_series({80.0, 90.0, 70.0})},
      {"science", pluss::make_series({75.0, 88.0, 92.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  auto renamed = scores.copy();
  renamed.rename_("math", "mathematics");

  std::cout << scores.features()[0] << "\n";    // still "math"
  std::cout << renamed.features()[0] << "\n";   // "mathematics"
  return 0;
}
