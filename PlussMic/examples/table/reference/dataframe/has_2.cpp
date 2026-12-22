#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"quiz", pluss::make_series({84.0, 90.0, 84.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out_has = scores.has(84.0);
  std::cout << out_has; std::cout << "\n";
  return 0;
}
