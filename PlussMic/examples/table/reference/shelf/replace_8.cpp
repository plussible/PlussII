#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = Shelf(pluss::make_series({404.0, 200.0, 404.0, 500.0}));
  auto out5 = codes.replace(404.0, 0.0);
  auto via_series = codes.replace(pluss::make_series({404.0}), pluss::make_series({0.0}));
  // via_series is identical to out5 from Example 5.
  std::cout << via_series << "\n";
  return 0;
}
