#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  auto per_case = Shelf(pluss::make_series({84.0, 90.0, 72.0}));
  auto out_case = scores.compare(per_case, Axis::Case);
  std::cout << out_case; std::cout << "\n";
  return 0;
}
