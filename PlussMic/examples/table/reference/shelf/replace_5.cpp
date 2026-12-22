#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = Shelf(pluss::make_series({404.0, 200.0, 404.0, 500.0}));
  auto out5 = codes.replace(404.0, 0.0);
  std::cout << out5; std::cout << "\n";
  return 0;
}
