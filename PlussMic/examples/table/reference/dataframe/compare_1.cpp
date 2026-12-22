#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out = scores.compare(84.0);
  std::cout << out; std::cout << "\n";
  auto out_ne = scores.ne(84.0);
  std::cout << out_ne; std::cout << "\n";
  return 0;
}
