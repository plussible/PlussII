#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 3.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0}))},
  });
  auto identity = DataFrame({
      {"p", Shelf(pluss::make_series({1.0, 0.0}))},
      {"q", Shelf(pluss::make_series({0.0, 1.0}))},
  });
  std::cout << a.matmul(identity) << "\n";
  return 0;
}
